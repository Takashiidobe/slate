use super::PassContext;
use crate::def_use::{DefUse, deep};
use foldhash::{HashSet, HashSetExt};
use slate_ir::*;
use slate_parser::ast::Span;

const MAX_DISTANCE: usize = 32;

pub(super) fn transform(function: &mut Function, cx: &mut PassContext) {
    let record_captures = cx.captured;
    let macro_values = &cx.module.macro_values;
    let Some(body) = &mut function.body else {
        return;
    };
    let def_use = DefUse::of(body);
    let mut locals = HashSet::new();
    if let Parameters::Prototype { fixed, .. } = &function.parameters {
        locals.extend(
            fixed
                .iter()
                .filter(|parameter| plain(&parameter.value.access))
                .map(|parameter| parameter.value.id),
        );
    }
    collect_locals(body, &mut locals);
    locals.retain(|id| !def_use.escapes(*id));
    let context = Context {
        def_use: &def_use,
        locals: &locals,
        record_captures,
        macro_values,
    };
    context.statements(body);
    walk_function_body(body, &mut TemplateBlocks { context: &context });
}

struct TemplateBlocks<'c, 'a> {
    context: &'c Context<'a>,
}

impl Visitor for TemplateBlocks<'_, '_> {
    fn rewrite_value(&mut self, value: &mut Value) {
        if self.context.macro_values.contains_key(&value.node.id)
            && let ValueKind::StatementExpression(evaluation) = &mut value.node.value
        {
            self.context
                .list(&mut evaluation.statements, Some(&mut evaluation.value));
            self.context.statements_nested(&mut evaluation.statements);
        }
    }
}

fn plain(access: &Access) -> bool {
    !access.volatile && !access.atomic
}

fn collect_locals(body: &mut [Span<Statement>], locals: &mut HashSet<BindingId>) {
    for statement in body {
        deep(|| match &mut statement.value {
            Statement::Let(variable) => {
                if variable.storage == StorageDuration::Automatic && plain(&variable.access) {
                    locals.insert(variable.id);
                }
            }
            Statement::Temporary { id, .. } => {
                locals.insert(*id);
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "every other statement only nests lists, which children() lists"
            )]
            other => {
                for list in children(other) {
                    collect_locals(list, locals);
                }
                for evaluation in evaluations(other) {
                    collect_locals(&mut evaluation.statements, locals);
                }
            }
        });
    }
}

pub(super) fn children(statement: &mut Statement) -> Vec<&mut Vec<Span<Statement>>> {
    match statement {
        Statement::Block(body)
        | Statement::Defer(body)
        | Statement::LabeledBlock { body, .. }
        | Statement::While { body, .. }
        | Statement::DoWhile { body, .. }
        | Statement::Switch { body, .. }
        | Statement::Case { body, .. }
        | Statement::Default { body, .. }
        | Statement::Label { body, .. } => vec![body],
        Statement::If {
            then_body,
            else_body,
            ..
        } => {
            let mut lists = vec![then_body];
            if let Some(body) = else_body {
                lists.push(body);
            }
            lists
        }
        Statement::For { init, body, .. } => vec![init, body],
        Statement::SehTry { body, handler, .. } => match handler {
            SehHandler::Except { body: handler, .. } | SehHandler::Finally(handler) => {
                vec![body, handler]
            }
        },
        Statement::MacroExpansion { .. }
        | Statement::NestedFunction(_)
        | Statement::OmpParallel(_)
        | Statement::OmpFor(_)
        | Statement::Comment(_)
        | Statement::Null
        | Statement::Fence { .. }
        | Statement::Assert { .. }
        | Statement::Temporary { .. }
        | Statement::Let(_)
        | Statement::Write { .. }
        | Statement::Expression(_)
        | Statement::Return(_)
        | Statement::Break(_)
        | Statement::Continue(_)
        | Statement::Goto(_)
        | Statement::ComputedGoto(_)
        | Statement::Asm(_)
        | Statement::SehLeave(_) => Vec::new(),
    }
}

pub(super) fn children_and_expansions(statement: &mut Statement) -> Vec<&mut Vec<Span<Statement>>> {
    match statement {
        Statement::MacroExpansion { body, .. } => vec![body],
        #[expect(
            slate::sensitive_wildcard,
            reason = "every other statement nests the lists children() returns"
        )]
        other => children(other),
    }
}

pub(super) fn evaluations(statement: &mut Statement) -> Vec<&mut Evaluation> {
    match statement {
        Statement::While { condition, .. } | Statement::DoWhile { condition, .. } => {
            vec![condition]
        }
        Statement::For {
            condition,
            increment,
            ..
        } => condition.iter_mut().chain(increment.iter_mut()).collect(),
        Statement::SehTry {
            handler: SehHandler::Except { filter, .. },
            ..
        } => vec![filter],
        #[expect(
            slate::sensitive_wildcard,
            reason = "only loops and SEH filters carry evaluations with hoisted statements"
        )]
        _ => Vec::new(),
    }
}

fn arith_traps(semantics: ArithSema) -> bool {
    matches!(
        semantics,
        ArithSema::Integer {
            overflow: Overflow::Trap
        } | ArithSema::ShiftLeft {
            overflow: Overflow::Trap,
            ..
        } | ArithSema::ComplexInteger {
            overflow: Overflow::Trap,
            ..
        }
    )
}

fn arith_may_ub(semantics: ArithSema) -> bool {
    matches!(
        semantics,
        ArithSema::Integer {
            overflow: Overflow::Undefined
        } | ArithSema::Division { .. }
            | ArithSema::ShiftLeft { .. }
            | ArithSema::ShiftRight { .. }
            | ArithSema::ComplexInteger {
                overflow: Overflow::Undefined,
                ..
            }
            | ArithSema::ComplexInteger {
                by_zero: Some(_),
                ..
            }
            | ArithSema::FixedPoint {
                overflow: FixedOverflow::Undefined,
                ..
            }
            | ArithSema::FixedPoint {
                by_zero: Some(_),
                ..
            }
            | ArithSema::FixedPoint {
                amount_out_of_range: Some(_),
                ..
            }
    )
}

#[derive(Default)]
struct Summary {
    effects: bool,
    traps: bool,
    may_ub: bool,
    memory: bool,
    reads: HashSet<BindingId>,
    writes: HashSet<BindingId>,
}

impl Summary {
    fn effectful(&self) -> bool {
        self.effects || !self.writes.is_empty()
    }

    fn conflicts(&self, other: &Summary) -> bool {
        if self.traps && other.may_ub {
            return true;
        }
        if self.effectful() {
            other.effectful()
                || other.memory
                || !self.writes.is_disjoint(&other.reads)
                || !self.reads.is_disjoint(&other.writes)
        } else {
            !self.reads.is_disjoint(&other.writes) || (self.memory && other.effects)
        }
    }
}

struct Context<'a> {
    def_use: &'a DefUse,
    locals: &'a HashSet<BindingId>,
    record_captures: &'a HashSet<BindingId>,
    macro_values: &'a MacroValues,
}

enum Site {
    Following(usize),
    Tail,
}

impl Context<'_> {
    fn statements(&self, body: &mut Vec<Span<Statement>>) {
        self.list(body, None);
        for statement in body {
            deep(|| {
                self.expansion_body(&mut statement.value);
                for list in children(&mut statement.value) {
                    self.statements(list);
                }
                for evaluation in evaluations(&mut statement.value) {
                    self.list(&mut evaluation.statements, Some(&mut evaluation.value));
                    self.statements_nested(&mut evaluation.statements);
                }
            });
        }
    }

    fn expansion_body(&self, statement: &mut Statement) {
        if let Statement::MacroExpansion { body, .. } = statement {
            self.statements(body);
        }
    }

    fn statements_nested(&self, body: &mut [Span<Statement>]) {
        for statement in body {
            deep(|| {
                self.expansion_body(&mut statement.value);
                for list in children(&mut statement.value) {
                    self.statements(list);
                }
            });
        }
    }

    fn list(&self, body: &mut Vec<Span<Statement>>, mut tail: Option<&mut Value>) {
        let mut index = 0;
        while index < body.len() {
            let site = match self.site(&body[index].value, &body[index + 1..], tail.as_deref()) {
                Some(site) => Some(site),
                None => self.branch_site(body, index, tail.as_deref()),
            };
            let Some(site) = site else {
                index += 1;
                continue;
            };
            let (head, following) = body.split_at_mut(index + 1);
            let Statement::Temporary {
                id, initializer, ..
            } = &mut head[index].value
            else {
                index += 1;
                continue;
            };
            let values = match site {
                Site::Following(distance) => own_values(&mut following[distance].value),
                Site::Tail => tail.as_deref_mut().into_iter().collect(),
            };
            *initializer = substitute(values, *id, initializer.take());
            if initializer.is_some() {
                index += 1;
            } else {
                body.remove(index);
            }
        }
    }

    fn site(
        &self,
        statement: &Statement,
        following: &[Span<Statement>],
        tail: Option<&Value>,
    ) -> Option<Site> {
        let Statement::Temporary { id, .. } = statement else {
            return None;
        };
        if !self.def_use.single_read(*id) {
            return None;
        }
        self.initializer_site(statement, following, tail)
    }

    fn branch_site(
        &self,
        body: &mut Vec<Span<Statement>>,
        index: usize,
        tail: Option<&Value>,
    ) -> Option<Site> {
        let Statement::Temporary {
            id,
            ty,
            initializer: None,
            unsequenced: false,
        } = &body[index].value
        else {
            return None;
        };
        let (id, ty) = (*id, ty.clone());
        if !self.def_use.written_twice_then_read(id) {
            return None;
        }
        let branches = body.get(index + 1)?;
        let Statement::If {
            init,
            condition,
            then_body,
            else_body: Some(else_body),
            folded: None,
        } = &branches.value
        else {
            return None;
        };
        if !init.is_empty() {
            return None;
        }
        let mut region = Scan::new(self, None);
        region.statement(&branches.value);
        if region.regions {
            return None;
        }
        let then_value = branch_value(then_body, id, &ty)?;
        let else_value = branch_value(else_body, id, &ty)?;
        let kind = match (&then_value.node.value, &else_value.node.value) {
            (_, ValueKind::Constant(Number::Bool(false)))
                if ty == Type::Bool && condition.ty == Type::Bool =>
            {
                ValueKind::Logical {
                    op: LogicalOp::And,
                    left: Box::new(condition.clone()),
                    right: Box::new(then_value),
                }
            }
            (ValueKind::Constant(Number::Bool(true)), _)
                if ty == Type::Bool && condition.ty == Type::Bool =>
            {
                ValueKind::Logical {
                    op: LogicalOp::Or,
                    left: Box::new(condition.clone()),
                    right: Box::new(else_value),
                }
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "only a bool arm that is the short-circuit constant rejoins as && or ||"
            )]
            _ => ValueKind::Conditional {
                condition: Box::new(condition.clone()),
                then_value: Box::new(then_value),
                else_value: Box::new(else_value),
            },
        };
        let candidate = Statement::Temporary {
            id,
            ty: ty.clone(),
            initializer: Some(Value {
                ty,
                node: branches.derive(kind),
            }),
            unsequenced: false,
        };
        let site = self.initializer_site(&candidate, &body[index + 2..], tail)?;
        body[index].value = candidate;
        body.remove(index + 1);
        if let Statement::Temporary {
            initializer: Some(initializer),
            ..
        } = &mut body[index].value
        {
            self.arms(initializer);
        }
        Some(site)
    }

    fn arms(&self, value: &mut Value) {
        let arms = match &mut value.node.value {
            ValueKind::Conditional {
                then_value,
                else_value,
                ..
            } => vec![then_value, else_value],
            ValueKind::Logical { right, .. } => vec![right],
            #[expect(
                slate::sensitive_wildcard,
                reason = "branch_site builds only conditionals and logical operators"
            )]
            _ => Vec::new(),
        };
        for arm in arms {
            let ValueKind::StatementExpression(evaluation) = &mut arm.node.value else {
                continue;
            };
            self.list(&mut evaluation.statements, Some(&mut evaluation.value));
            self.statements_nested(&mut evaluation.statements);
            if evaluation.statements.is_empty()
                && let ValueKind::StatementExpression(evaluation) =
                    std::mem::replace(&mut arm.node.value, ValueKind::Void)
            {
                **arm = evaluation.value;
            }
        }
    }

    fn initializer_site(
        &self,
        statement: &Statement,
        following: &[Span<Statement>],
        tail: Option<&Value>,
    ) -> Option<Site> {
        let Statement::Temporary {
            id,
            ty,
            initializer: Some(initializer),
            unsequenced: false,
        } = statement
        else {
            return None;
        };
        if initializer.ty != *ty
            || literal_address(initializer)
            || self.record_captures.contains(id)
        {
            return None;
        }
        let mut producer = Scan::new(self, None);
        producer.value(initializer);
        if producer.found || producer.rejected {
            return None;
        }
        self.movable(*id, &producer.summary, following, tail)
    }

    fn movable(
        &self,
        temporary: BindingId,
        producer: &Summary,
        following: &[Span<Statement>],
        tail: Option<&Value>,
    ) -> Option<Site> {
        let mut between = Scan::new(self, Some(temporary));
        for (distance, statement) in following.iter().enumerate() {
            if distance >= MAX_DISTANCE {
                return None;
            }
            let mut own = Scan::new(self, Some(temporary));
            own.own_values(&statement.value);
            if own.found {
                return own
                    .accepts(producer, &between.summary)
                    .then_some(Site::Following(distance));
            }
            between.statement(&statement.value);
            if between.found || between.rejected {
                return None;
            }
        }
        let mut own = Scan::new(self, Some(temporary));
        own.value(tail?);
        (own.found && own.accepts(producer, &between.summary)).then_some(Site::Tail)
    }
}

fn branch_value(body: &[Span<Statement>], temporary: BindingId, ty: &Type) -> Option<Value> {
    let (last, earlier) = body.split_last()?;
    let Statement::Write {
        place:
            Place {
                kind: PlaceKind::Binding(target),
                access,
                ..
            },
        value,
        ordering: None,
        unsequenced: false,
    } = &last.value
    else {
        return None;
    };
    if *target != temporary || !plain(access) || value.ty != *ty {
        return None;
    }
    if earlier.is_empty() {
        return Some(value.clone());
    }
    Some(Value {
        ty: ty.clone(),
        node: last.derive(ValueKind::StatementExpression(Box::new(Evaluation {
            statements: earlier.to_vec(),
            value: value.clone(),
        }))),
    })
}

fn literal_address(value: &Value) -> bool {
    matches!(
        &value.node.value,
        ValueKind::AddressOf(Place {
            kind: PlaceKind::CompoundLiteral {
                storage: StorageDuration::Automatic,
                ..
            },
            ..
        })
    )
}

fn own_values(statement: &mut Statement) -> Vec<&mut Value> {
    match statement {
        Statement::Expression(value)
        | Statement::Return(Some(value))
        | Statement::If {
            condition: value, ..
        }
        | Statement::Switch {
            discriminant: value,
            ..
        }
        | Statement::Temporary {
            initializer: Some(value),
            ..
        }
        | Statement::Assert {
            condition: Some(value),
            ..
        } => vec![value],
        Statement::Write { place, value, .. } => {
            let mut values = vec![value];
            place_values(place, &mut values);
            values
        }
        Statement::Let(variable) => variable.initializer.iter_mut().collect(),
        #[expect(
            slate::sensitive_wildcard,
            reason = "mirrors Scan::own_values: no other statement has a value evaluated once before its nested statements"
        )]
        _ => Vec::new(),
    }
}

fn place_values<'p>(place: &'p mut Place, values: &mut Vec<&'p mut Value>) {
    match &mut place.kind {
        PlaceKind::Binding(_) => {}
        PlaceKind::Deref(value)
        | PlaceKind::CompoundLiteral {
            initializer: value, ..
        }
        | PlaceKind::Temporary {
            initializer: value, ..
        } => values.push(value),
        PlaceKind::ComplexPart { base, .. }
        | PlaceKind::Field { base, .. }
        | PlaceKind::Swizzle { base, .. } => place_values(base, values),
        PlaceKind::Lane { base, index } => {
            place_values(base, values);
            values.push(index);
        }
        PlaceKind::Index { base, index } => {
            values.push(base);
            values.push(index);
        }
    }
}

struct Substitute {
    temporary: BindingId,
    initializer: Option<Value>,
}

impl Visitor for Substitute {
    fn rewrite_value(&mut self, value: &mut Value) {
        if let ValueKind::Read {
            place:
                Place {
                    kind: PlaceKind::Binding(binding),
                    ..
                },
            ..
        } = &value.node.value
            && *binding == self.temporary
            && let Some(initializer) = self.initializer.take()
        {
            *value = initializer;
        }
    }
}

fn substitute(
    values: Vec<&mut Value>,
    temporary: BindingId,
    initializer: Option<Value>,
) -> Option<Value> {
    let mut substitute = Substitute {
        temporary,
        initializer,
    };
    for value in values {
        if substitute.initializer.is_none() {
            break;
        }
        walk_function_value(value, &mut substitute);
    }
    substitute.initializer
}

struct Scan<'c, 'a> {
    context: &'c Context<'a>,
    temporary: Option<BindingId>,
    summary: Summary,
    found: bool,
    rejected: bool,
    conditional: bool,
    conditional_depth: u32,
    nested_depth: u32,
    regions: bool,
}

impl<'c, 'a> Scan<'c, 'a> {
    fn new(context: &'c Context<'a>, temporary: Option<BindingId>) -> Self {
        Self {
            context,
            temporary,
            summary: Summary::default(),
            found: false,
            rejected: false,
            conditional: false,
            conditional_depth: 0,
            nested_depth: 0,
            regions: false,
        }
    }

    fn accepts(&self, producer: &Summary, between: &Summary) -> bool {
        !self.rejected
            && !(self.conditional && producer.effectful())
            && !producer.conflicts(between)
            && !producer.conflicts(&self.summary)
    }

    fn own_values(&mut self, statement: &Statement) {
        match statement {
            Statement::Expression(value) | Statement::Return(Some(value)) => {
                self.value(value);
            }
            Statement::If { condition, .. } => {
                self.value(condition);
            }
            Statement::Switch { discriminant, .. } => {
                self.value(discriminant);
            }
            Statement::Write {
                place,
                value,
                ordering,
                ..
            } => self.assign(place, value, ordering.is_some()),
            Statement::Let(variable) => {
                if variable.cleanup.is_some() {
                    self.summary.effects = true;
                }
                if let Some(value) = &variable.initializer {
                    self.value(value);
                }
            }
            Statement::Temporary {
                initializer: Some(value),
                ..
            }
            | Statement::Assert {
                condition: Some(value),
                debug_only: false,
                ..
            } => {
                self.value(value);
            }
            Statement::Assert {
                condition: Some(value),
                debug_only: true,
                ..
            } => self.conditionally(|scan| scan.value(value)),
            #[expect(
                slate::sensitive_wildcard,
                reason = "every other statement has no value evaluated once before its nested statements"
            )]
            _ => {}
        }
    }

    fn nested<T>(&mut self, scan: impl FnOnce(&mut Self) -> T) -> T {
        self.nested_depth += 1;
        self.regions = true;
        let result = scan(self);
        self.nested_depth -= 1;
        result
    }

    fn conditionally<T>(&mut self, scan: impl FnOnce(&mut Self) -> T) -> T {
        self.conditional_depth += 1;
        let result = scan(self);
        self.conditional_depth -= 1;
        result
    }

    fn statements(&mut self, body: &[Span<Statement>]) {
        for statement in body {
            deep(|| self.statement(&statement.value));
        }
    }

    fn evaluation(&mut self, evaluation: &Evaluation) {
        self.statements(&evaluation.statements);
        self.value(&evaluation.value);
    }

    fn statement(&mut self, statement: &Statement) {
        match statement {
            Statement::Comment(_) | Statement::Null => {}
            Statement::Expression(_)
            | Statement::Write { .. }
            | Statement::Let(_)
            | Statement::Temporary { .. } => self.own_values(statement),
            Statement::Return(value) => {
                self.summary.effects = true;
                if let Some(value) = value {
                    self.value(value);
                }
            }
            Statement::Assert {
                condition,
                debug_only,
                ..
            } => self.asserted(condition.as_ref(), *debug_only),
            Statement::Block(body) | Statement::LabeledBlock { body, .. } => self.statements(body),
            Statement::If {
                condition,
                then_body,
                else_body,
                ..
            } => {
                self.value(condition);
                self.statements(then_body);
                if let Some(body) = else_body {
                    self.statements(body);
                }
            }
            Statement::While {
                condition, body, ..
            }
            | Statement::DoWhile {
                body, condition, ..
            } => {
                self.evaluation(condition);
                self.statements(body);
            }
            Statement::For {
                init,
                condition,
                increment,
                body,
                ..
            } => {
                self.statements(init);
                if let Some(condition) = condition {
                    self.evaluation(condition);
                }
                if let Some(increment) = increment {
                    self.evaluation(increment);
                }
                self.statements(body);
            }
            Statement::Switch {
                discriminant, body, ..
            } => {
                self.value(discriminant);
                self.statements(body);
            }
            Statement::MacroExpansion { body, .. } => self.nested(|scan| scan.statements(body)),
            Statement::Fence { .. }
            | Statement::Break(_)
            | Statement::Continue(_)
            | Statement::Goto(_)
            | Statement::SehLeave(_)
            | Statement::Case { .. }
            | Statement::Default { .. }
            | Statement::Label { .. }
            | Statement::ComputedGoto(_)
            | Statement::Asm(_)
            | Statement::SehTry { .. }
            | Statement::Defer(_)
            | Statement::OmpParallel(_)
            | Statement::OmpFor(_)
            | Statement::NestedFunction(_) => self.rejected = true,
        }
    }

    fn effect_unless_ancestor(&mut self, found_before: bool) {
        if found_before || !self.found {
            self.summary.effects = true;
        }
    }

    fn asserted(&mut self, condition: Option<&Value>, debug_only: bool) {
        let before = self.found;
        match condition {
            Some(condition) if debug_only => self.conditionally(|scan| scan.value(condition)),
            Some(condition) => self.value(condition),
            None => {}
        }
        self.effect_unless_ancestor(before);
    }

    fn assign(&mut self, place: &Place, value: &Value, atomic: bool) {
        let before = self.found;
        self.value(value);
        if self.found && !before {
            self.address(place);
        } else {
            if atomic {
                self.summary.effects = true;
            }
            self.target(place);
        }
    }

    fn local(&self, binding: BindingId) -> bool {
        self.context.locals.contains(&binding)
    }

    fn target(&mut self, place: &Place) {
        match &place.kind {
            PlaceKind::Binding(binding) if self.local(*binding) => {
                self.summary.writes.insert(*binding);
                if !plain(&place.access) {
                    self.summary.effects = true;
                    self.address(place);
                }
            }
            #[expect(slate::sensitive_wildcard, reason = "any other place may alias memory")]
            _ => {
                self.summary.effects = true;
                self.address(place);
            }
        }
    }

    fn update(&mut self, place: &Place) {
        if let PlaceKind::Binding(binding) = place.kind
            && self.local(binding)
        {
            self.summary.reads.insert(binding);
        }
        self.target(place);
    }

    fn update_in_place(&mut self, place: &Place, computation: &Value) {
        let before = self.found;
        self.value(computation);
        self.address(place);
        let stores_after_temporary = self.found && !before;
        match place.kind {
            PlaceKind::Binding(binding) if self.local(binding) => {
                self.summary.reads.insert(binding);
                if !stores_after_temporary {
                    self.summary.writes.insert(binding);
                }
                if !plain(&place.access) {
                    self.summary.memory = true;
                    self.summary.effects = true;
                }
            }
            #[expect(slate::sensitive_wildcard, reason = "any other place may alias memory")]
            _ => {
                self.summary.memory = true;
                self.summary.effects |= !stores_after_temporary || !plain(&place.access);
            }
        }
    }

    fn read(&mut self, place: &Place) {
        if self.context.macro_values.contains_key(&place.id) {
            self.nested(|scan| scan.read_kind(place));
        } else {
            self.read_kind(place);
        }
    }

    fn read_kind(&mut self, place: &Place) {
        if !plain(&place.access) {
            self.summary.effects = true;
        }
        match &place.kind {
            PlaceKind::Binding(binding) if self.temporary == Some(*binding) => {
                self.found = true;
                if self.conditional_depth > 0 {
                    self.conditional = true;
                }
                if self.nested_depth > 0 {
                    self.rejected = true;
                }
            }
            PlaceKind::Binding(binding) if self.local(*binding) => {
                self.summary.reads.insert(*binding);
            }
            PlaceKind::Binding(_) => self.summary.memory = true,
            PlaceKind::Field { base, .. }
            | PlaceKind::ComplexPart { base, .. }
            | PlaceKind::Swizzle { base, .. } => self.read(base),
            PlaceKind::Lane { base, index } => {
                self.read(base);
                self.value(index);
            }
            PlaceKind::Deref(_)
            | PlaceKind::Index { .. }
            | PlaceKind::CompoundLiteral { .. }
            | PlaceKind::Temporary { .. } => {
                self.summary.memory = true;
                self.address(place);
            }
        }
    }

    fn address(&mut self, place: &Place) {
        if self.context.macro_values.contains_key(&place.id) {
            self.nested(|scan| scan.address_kind(place));
        } else {
            self.address_kind(place);
        }
    }

    fn address_kind(&mut self, place: &Place) {
        match &place.kind {
            PlaceKind::Binding(binding) => {
                if self.temporary == Some(*binding) {
                    self.found = true;
                    self.rejected = true;
                }
            }
            PlaceKind::Deref(value) => self.value(value),
            PlaceKind::CompoundLiteral { initializer, .. }
            | PlaceKind::Temporary { initializer, .. } => self.value(initializer),
            PlaceKind::ComplexPart { base, .. }
            | PlaceKind::Field { base, .. }
            | PlaceKind::Swizzle { base, .. } => self.address(base),
            PlaceKind::Lane { base, index } => {
                self.address(base);
                self.value(index);
            }
            PlaceKind::Index { base, index } => {
                self.value(base);
                self.value(index);
            }
        }
    }

    fn value(&mut self, value: &Value) {
        if self.context.macro_values.contains_key(&value.node.id) {
            self.nested(|scan| deep(|| scan.value_kind(&value.node.value)));
        } else {
            deep(|| self.value_kind(&value.node.value));
        }
    }

    fn value_kind(&mut self, kind: &ValueKind) {
        match kind {
            ValueKind::Read { place, ordering } => {
                if ordering.is_some() {
                    self.summary.effects = true;
                }
                if !matches!(place.kind, PlaceKind::Binding(id) if self.temporary == Some(id)) {
                    self.summary.may_ub = true;
                }
                self.read(place);
            }
            ValueKind::AddressOf(place)
            | ValueKind::ArrayDecay { place, .. }
            | ValueKind::FunctionDecay { place } => self.address(place),
            ValueKind::VaArg { list: place, .. }
            | ValueKind::VaStart { list: place, .. }
            | ValueKind::VaEnd { list: place, .. } => {
                self.summary.effects = true;
                self.address(place);
            }
            ValueKind::VaCopy {
                destination,
                source,
                ..
            } => {
                self.summary.effects = true;
                self.address(destination);
                self.address(source);
            }
            ValueKind::Store {
                place,
                value,
                ordering,
                ..
            } => self.assign(place, value, ordering.is_some()),
            ValueKind::Update {
                place,
                computation,
                ordering: None,
                ..
            } => self.update_in_place(place, computation),
            ValueKind::Update {
                place, computation, ..
            } => {
                self.summary.effects = true;
                self.update(place);
                self.value(computation);
            }
            ValueKind::CompareExchange {
                place,
                expected,
                desired,
                ..
            } => {
                let before = self.found;
                self.address(place);
                self.value(expected);
                self.value(desired);
                self.effect_unless_ancestor(before);
            }
            ValueKind::Overflow {
                left,
                right,
                result,
                ..
            } => {
                self.value(left);
                self.value(right);
                if let Some(place) = result.place() {
                    self.target(place);
                }
            }
            ValueKind::Call {
                callee, arguments, ..
            } => {
                let before = self.found;
                if let Callee::Indirect(value) = callee {
                    self.value(value);
                }
                for argument in arguments {
                    self.value(argument);
                }
                self.effect_unless_ancestor(before);
            }
            ValueKind::Intrinsic { arguments, .. } => {
                let before = self.found;
                for argument in arguments {
                    self.value(argument);
                }
                self.effect_unless_ancestor(before);
            }
            ValueKind::Logical { left, right, .. } => {
                self.value(left);
                self.conditionally(|scan| scan.value(right));
            }
            ValueKind::Conditional {
                condition,
                then_value,
                else_value,
            } => {
                self.value(condition);
                self.conditionally(|scan| {
                    scan.value(then_value);
                    scan.value(else_value);
                });
            }
            ValueKind::Arith {
                left,
                right,
                semantics,
                ..
            } => {
                if arith_traps(*semantics) {
                    self.summary.effects = true;
                    self.summary.traps = true;
                }
                if arith_may_ub(*semantics) {
                    self.summary.may_ub = true;
                }
                self.value(left);
                self.value(right);
            }
            ValueKind::PointerOffset {
                pointer: left,
                amount: right,
                overflow,
                ..
            } => {
                match overflow {
                    Overflow::Trap => {
                        self.summary.effects = true;
                        self.summary.traps = true;
                    }
                    Overflow::Undefined => self.summary.may_ub = true,
                    Overflow::Wrap => {}
                }
                self.value(left);
                self.value(right);
            }
            ValueKind::Compare { left, right, .. }
            | ValueKind::PointerDifference { left, right, .. }
            | ValueKind::Sequence { left, right }
            | ValueKind::Lane {
                vector: left,
                index: right,
            } => {
                self.value(left);
                self.value(right);
            }
            ValueKind::Aggregate { members, .. } => {
                for member in members {
                    self.value(&member.value);
                }
            }
            ValueKind::Shuffle { left, right, mask } => {
                self.value(left);
                if let Some(right) = right {
                    self.value(right);
                }
                if let ShuffleMask::Dynamic(mask) = mask {
                    self.value(mask);
                }
            }
            ValueKind::Capture { extent, value, .. } => {
                self.value(extent);
                self.value(value);
            }
            ValueKind::Unary {
                operand, semantics, ..
            } => {
                if arith_traps(*semantics) {
                    self.summary.effects = true;
                    self.summary.traps = true;
                }
                if arith_may_ub(*semantics) {
                    self.summary.may_ub = true;
                }
                self.value(operand);
            }
            ValueKind::Copy { operand, .. }
            | ValueKind::FloatClass { operand, .. }
            | ValueKind::Convert { operand, .. } => self.value(operand),
            ValueKind::StatementExpression(evaluation) => {
                self.nested(|scan| scan.evaluation(evaluation));
            }
            ValueKind::Block(block) => {
                self.summary.effects = true;
                for capture in &block.captures {
                    if self.temporary == Some(capture.id) {
                        self.found = true;
                        self.rejected = true;
                    } else if self.local(capture.id) {
                        self.summary.reads.insert(capture.id);
                    }
                }
            }
            ValueKind::Assert {
                condition,
                debug_only,
                ..
            } => self.asserted(condition.as_deref(), *debug_only),
            ValueKind::Fence { .. } | ValueKind::Seh(_) => self.summary.effects = true,
            ValueKind::OldValue
            | ValueKind::Constant(_)
            | ValueKind::LayoutQuery { .. }
            | ValueKind::Null
            | ValueKind::LabelAddress(_)
            | ValueKind::Void
            | ValueKind::CodeUnits(_) => {}
        }
    }
}

#[cfg(test)]
#[expect(
    clippy::expect_used,
    clippy::panic,
    reason = "unit tests fail loudly on unexpected fixtures"
)]
mod tests {
    use super::super::{Passes, Slot};
    use slate_ir::parse::parse_module;
    use slate_ir::{Module, Statement, ValueKind};

    fn run_inline_temps(ir: &str) -> Module {
        let mut module = parse_module(ir).expect("valid IR");
        Passes::named("inline-temps")
            .expect("pass exists")
            .run(&mut module, Slot::BeforeMacroKeep);
        module
    }

    fn base_module(body: &str) -> String {
        format!(
            r#"module {{
    target "x86_64-unknown-linux-gnu" {{
        endian = little;
        pointer [size=8, align=8];
        stack_alignment = 16;
        long_double = f80;
        storage bool [size=1, align=1];
        storage i8, u8 [size=1, align=1];
        storage i16, u16 [size=2, align=2];
        storage i32, u32 [size=4, align=4];
        storage i64, u64 [size=8, align=8];
        storage i128, u128 [size=16, align=16];
        storage bf16 [size=2, align=2];
        storage f16 [size=2, align=2];
        storage f32 [size=4, align=4];
        storage f64 [size=8, align=8];
        storage f80 [size=16, align=16];
        storage f128 [size=16, align=16];
        storage d32 [size=4, align=4];
        storage d64 [size=8, align=8];
        storage d128 [size=16, align=16];
    }}
    atomic_layout = unchanged;
    fn %0 @test(%1 x: u32, %2 y: u32) -> u32 [linkage=external] [fallthrough=ub_if_used] {{
{body}
    }}
}}"#
        )
    }

    #[test]
    fn non_plain_local_write_blocks_inlining_plain_read() {
        for qual in ["atomic=seq_cst", "volatile"] {
            let ir = base_module(&format!(
                "        let %3: u32 [synthetic] = read<u32>(%2);
        write<u32, {qual}>(%2, const<u32>(1));
        return read<u32>(%3);"
            ));
            let module = run_inline_temps(&ir);
            let printed = module.display(false).to_string();
            assert!(
                printed.contains("let %3: u32 [synthetic] = read<u32>(%2);"),
                "{qual} write allowed plain read to move past it:\n{printed}"
            );
        }
    }

    #[test]
    fn non_plain_local_update_in_place_blocks_inlining_plain_read() {
        let ir = base_module(
            "        let %3: u32 [synthetic] = read<u32>(%2);
        write<u32, volatile>(%2, const<u32>(1));
        return read<u32>(%3);",
        );
        let mut module = parse_module(&ir).expect("valid IR");
        let body = module.functions[0].value.body.as_mut().expect("body");
        let stmt = std::mem::replace(&mut body[1].value, Statement::Null);
        let Statement::Write { place, value, .. } = stmt else {
            panic!("expected write");
        };
        body[1].value = Statement::Expression(slate_ir::Value {
            ty: place.ty.clone(),
            node: body[1].derive(ValueKind::Update {
                place,
                computation: Box::new(value),
                postfix: false,
                ordering: None,
            }),
        });
        Passes::named("inline-temps")
            .expect("pass exists")
            .run(&mut module, Slot::BeforeMacroKeep);
        let printed = module.display(false).to_string();
        assert!(
            printed.contains("let %3: u32 [synthetic] = read<u32>(%2);"),
            "volatile update allowed plain read to move past it:\n{printed}"
        );
    }
}
