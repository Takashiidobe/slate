use super::*;

impl Checker<'_, '_> {
    pub(super) fn compound(&mut self, body: &[Stmt]) -> CheckedStatements {
        let region = self.region;
        self.compound_start = true;
        let statements = self.checked_statements(body);
        self.region = region;
        statements
    }

    fn label_definition(&mut self, label: &Span<String>) {
        let scopes = self.context.seh_scopes.clone();
        self.context
            .label_scopes
            .insert(label.value.clone(), scopes);
        if let Some(&binding) = self.names.label_definitions.get(&label.id) {
            let scope = self.context.statement_expressions.clone();
            self.context.asm_label_scopes.insert(binding, scope);
        }
    }

    pub(super) fn result_label(&mut self, stmt: &Stmt) -> Result<StmtId, ResolveError> {
        self.types.resolve_region_type_arguments(stmt.id);
        self.compound_start = false;
        let StmtKind::Labeled { label, body } = &stmt.value else {
            self.context.labels.clear();
            if let StmtKind::Expr(result) = &stmt.value {
                self.expression(result);
            }
            return self.add_statement(stmt, HirStmtKind::Null);
        };
        if !self.types.flavor().is_gcc() {
            self.context.labels.clear();
        }
        self.context.labels.push(label.value.clone());
        self.label_definition(label);
        let inner = self.result_label(body);
        self.names
            .label_definitions
            .get(&label.id)
            .copied()
            .ok_or(ResolveError::Internal("missing label binding"))
            .and_then(|binding| {
                let kind = HirStmtKind::Label {
                    label: binding,
                    name: label.value.clone(),
                    body: vec![inner?],
                };
                self.add_statement(stmt, kind)
            })
    }

    fn body(&mut self, body: &Stmt) -> Built {
        self.statement_list(std::slice::from_ref(body))
    }

    pub(super) fn statement_list(&mut self, body: &[Stmt]) -> Built {
        self.checked_statements(body).finish()
    }

    fn checked_statements(&mut self, body: &[Stmt]) -> CheckedStatements {
        let mut statements = CheckedStatements::default();
        let mut position = 0;
        while position < body.len() {
            position += self.macro_region(&body[position..], 0, &mut statements);
        }
        statements
    }

    fn macro_region(&mut self, body: &[Stmt], level: usize, out: &mut CheckedStatements) -> usize {
        let first = &body[0];
        let Some(region) = self.types.macro_structure.region(first.id, level) else {
            let built = self.statement(first);
            out.append(built);
            return 1;
        };
        let mut inner = CheckedStatements::default();
        let mut position = 0;
        while position < body.len() {
            let start = position;
            let next_level = if start == 0 { level + 1 } else { 0 };
            position += self.macro_region(&body[start..], next_level, &mut inner);
            if body[start..position].iter().any(|s| s.id == region.last) {
                break;
            }
        }
        let built = inner.finish().and_then(|statements| {
            let kind = HirStmtKind::MacroRegion {
                expansion: region.expansion,
                statements,
            };
            self.add_statement(first, kind).map(|id| vec![id])
        });
        out.append(built);
        position
    }

    fn add_statement(&mut self, stmt: &Stmt, kind: HirStmtKind) -> Result<StmtId, ResolveError> {
        self.types.hir.add_stmt(HirStmt {
            site: Site::new(stmt),
            kind,
        })
    }

    pub(super) fn statement(&mut self, stmt: &Stmt) -> Built {
        let built = match self.statement_shape(stmt) {
            Ok(Elaborated::Inline(statements)) => return Ok(statements),
            Ok(Elaborated::Node(kind)) => self.add_statement(stmt, kind),
            Err(error) => Err(error.at(stmt.expansion)),
        };
        if matches!(stmt.value, StmtKind::For { .. }) {
            self.for_loops.insert(stmt.id, built.clone());
        }
        built.map(|id| vec![id])
    }

    pub(super) fn pragma<T>(
        &mut self,
        at: &Span<T>,
        pragma: &PragmaKind,
        placement: PragmaPlacement,
    ) {
        let result = self.pragmas.apply(&mut self.region, pragma, placement);
        self.report(at, result);
    }

    fn statement_shape(&mut self, stmt: &Stmt) -> Result<Elaborated, ResolveError> {
        self.types.resolve_region_type_arguments(stmt.id);
        let compound_start = self.compound_start;
        if !matches!(stmt.value, StmtKind::Pragma(_) | StmtKind::Comment(_)) {
            self.compound_start = false;
        }
        let gcc = self.types.flavor().is_gcc();
        let labels = match &stmt.value {
            StmtKind::Labeled { .. }
            | StmtKind::Attributed { .. }
            | StmtKind::Pragma(_)
            | StmtKind::Comment(_) => Vec::new(),
            StmtKind::SwitchLabel { .. } if gcc => Vec::new(),
            _ => std::mem::take(&mut self.context.labels),
        };
        match &stmt.value {
            StmtKind::StaticAssert(assertion) => {
                self.assertion(assertion);
                Ok(Elaborated::Inline(Vec::new()))
            }
            StmtKind::Decl(declaration) => {
                let group = self.declaration(stmt, declaration, false)?;
                Ok(Elaborated::Node(HirStmtKind::Declaration(group)))
            }
            StmtKind::Block(body) => Ok(Elaborated::Node(HirStmtKind::Compound(
                self.compound(body).finish()?,
            ))),
            StmtKind::NestedFunction(function) => {
                if !self.types.flavor().is_gcc() {
                    self.reject(stmt, "function definition is not allowed here");
                }
                let (body, header) = self.function(stmt.id, stmt.derive(()), false, function);
                Ok(Elaborated::Node(HirStmtKind::NestedFunction {
                    header: header?,
                    body,
                }))
            }
            StmtKind::If {
                condition,
                then_branch,
                else_branch,
            } => {
                let condition = self.condition(condition);
                let then_branch = self.body(then_branch);
                let else_branch = else_branch.as_ref().map(|branch| self.body(branch));
                Ok(Elaborated::Node(HirStmtKind::If {
                    condition: condition?,
                    then_branch: then_branch?,
                    else_branch: else_branch.transpose()?,
                }))
            }
            StmtKind::DoWhile { condition, body } => {
                let id = self.types.fresh_binding();
                let body = self.loop_body(id, labels, body);
                let condition = self.condition(condition);
                Ok(Elaborated::Node(HirStmtKind::DoWhile {
                    id,
                    body: body?,
                    condition: condition?,
                }))
            }
            StmtKind::While { condition, body } => {
                let id = self.types.fresh_binding();
                let condition = self.condition(condition);
                let body = self.loop_body(id, labels, body);
                Ok(Elaborated::Node(HirStmtKind::While {
                    id,
                    condition: condition?,
                    body: body?,
                }))
            }
            StmtKind::Switch { discriminant, body } => self
                .switch_statement(stmt, labels, discriminant, body)
                .map(Elaborated::Node),
            StmtKind::IfDeclaration {
                declaration,
                condition,
                then_branch,
                else_branch,
            } => {
                let region = self.region;
                let group = self.declaration(stmt, declaration, false)?;
                let condition = condition
                    .as_ref()
                    .map(|condition| self.condition(condition));
                let then_branch = self.body(then_branch);
                let else_branch = else_branch.as_ref().map(|branch| self.body(branch));
                self.region = region;
                let Some(condition) = condition else {
                    return Err(ResolveError::Unimplemented(
                        "selection statement declarations without a condition",
                    ));
                };
                let kind = HirStmtKind::If {
                    condition: condition?,
                    then_branch: then_branch?,
                    else_branch: else_branch.transpose()?,
                };
                self.selection_declaration(stmt, group, kind)
            }
            StmtKind::SwitchDeclaration {
                declaration,
                discriminant,
                body,
            } => {
                let region = self.region;
                let group = self.declaration(stmt, declaration, false)?;
                let switch = discriminant
                    .as_ref()
                    .map(|discriminant| self.switch_statement(stmt, labels, discriminant, body));
                self.region = region;
                let Some(switch) = switch else {
                    return Err(ResolveError::Unimplemented(
                        "selection statement declarations without a condition",
                    ));
                };
                self.selection_declaration(stmt, group, switch?)
            }
            StmtKind::For {
                init,
                condition,
                increment,
                body,
            } => {
                let id = self.types.fresh_binding();
                let init = init.as_ref().map_or(Ok(Vec::new()), |init| self.body(init));
                let condition = condition
                    .as_ref()
                    .map(|condition| self.condition(condition));
                let increment = increment.as_ref().map(|increment| {
                    let checked = self.checked_expression(increment);
                    self.built_expression(increment, checked, Vec::new())
                });
                let body = self.loop_body(id, labels, body);
                Ok(Elaborated::Node(HirStmtKind::For {
                    id,
                    init: init?,
                    condition: condition.transpose()?,
                    increment: increment.transpose()?,
                    body: body?,
                }))
            }
            StmtKind::SwitchLabel { label, body } => {
                let switch = self.context.switches.last().copied();
                if switch.is_none() {
                    self.reject(stmt, "case or default outside switch");
                } else if self
                    .context
                    .defer
                    .is_some_and(|entry| entry.switches == self.context.switches.len())
                {
                    self.reject(stmt, "cannot jump from switch statement to this case label");
                }
                let (start, end) = match label {
                    SwitchLabel::Case(value) => (
                        Some(self.case_value(stmt, switch, Slot::CaseStart, value)),
                        None,
                    ),
                    SwitchLabel::CaseRange { start, end } => (
                        Some(self.case_value(stmt, switch, Slot::CaseStart, start)),
                        Some(self.case_value(stmt, switch, Slot::CaseEnd, end)),
                    ),
                    SwitchLabel::Default => (None, None),
                };
                let body = self.body(body);
                let switch = switch
                    .ok_or(ResolveError::Internal("case or default outside switch"))?
                    .id;
                let body = body?;
                Ok(Elaborated::Node(match start {
                    None => HirStmtKind::Default { switch, body },
                    Some(start) => HirStmtKind::Case {
                        switch,
                        start: start?,
                        end: end.transpose()?,
                        body,
                    },
                }))
            }
            StmtKind::Break if self.context.break_targets.is_empty() => {
                self.reject(stmt, "break outside loop or switch");
                Err(ResolveError::Internal("break outside loop or switch"))
            }
            StmtKind::Continue if self.context.continue_targets.is_empty() => {
                self.reject(stmt, "continue outside loop");
                Err(ResolveError::Internal("continue outside loop"))
            }
            StmtKind::Break => {
                let breakables = self.context.break_targets.len();
                if !self.types.flavor().is_msvc()
                    && self
                        .context
                        .omp_loop
                        .as_ref()
                        .is_some_and(|range| range.contains(&breakables))
                {
                    self.reject(stmt, "break statement used with OpenMP for loop");
                }
                self.omp_exit(stmt, |entry| entry.breakables == breakables);
                self.finally_exit(stmt, |entry| entry.breakables == breakables);
                self.defer_exit(
                    stmt,
                    |entry| entry.breakables == breakables,
                    "cannot break out of a defer statement",
                );
                let target = self.context.break_targets[breakables - 1];
                Ok(Elaborated::Node(HirStmtKind::Break(target)))
            }
            StmtKind::Continue => {
                let loops = self.context.continue_targets.len();
                self.omp_exit(stmt, |entry| entry.loops == loops);
                self.finally_exit(stmt, |entry| entry.loops == loops);
                self.defer_exit(
                    stmt,
                    |entry| entry.loops == loops,
                    "cannot continue loop outside of enclosing defer statement",
                );
                let target = self.context.continue_targets[loops - 1];
                Ok(Elaborated::Node(HirStmtKind::Continue(target)))
            }
            StmtKind::Omp { directive, body } => {
                let omp = self.omp_region(stmt, directive, body)?;
                Ok(Elaborated::Node(HirStmtKind::Omp(Box::new(omp))))
            }
            StmtKind::Goto(label) => {
                self.context.seh_gotos.push(SehGoto {
                    at: stmt.derive(()),
                    label: label.value.clone(),
                    scopes: self.context.seh_scopes.clone(),
                });
                let binding = self
                    .types
                    .references
                    .get(&label.id)
                    .copied()
                    .ok_or(ResolveError::Internal("missing goto binding"))?;
                Ok(Elaborated::Node(HirStmtKind::Goto(binding)))
            }
            StmtKind::SehLeave => {
                let Some(&leave) = self.context.seh_leaves.last() else {
                    self.reject(stmt, "'__leave' statement not in __try block");
                    return Err(ResolveError::Internal(
                        "'__leave' statement not in __try block",
                    ));
                };
                let try_bodies = self.context.seh_leaves.len();
                self.finally_exit(stmt, |entry| entry.seh_try_bodies == try_bodies);
                self.defer_exit(
                    stmt,
                    |entry| entry.seh_try_bodies == try_bodies,
                    "cannot jump out of a defer statement",
                );
                Ok(Elaborated::Node(HirStmtKind::SehLeave(leave)))
            }
            StmtKind::Defer(body) => {
                let previous = self.context.defer.replace(self.exit_entry());
                self.context.seh_scopes.push(SehScope::defer(stmt.id));
                let body = self.body(body);
                self.context.seh_scopes.pop();
                self.context.defer = previous;
                Ok(Elaborated::Node(HirStmtKind::Defer(body?)))
            }
            StmtKind::SehTry { body, handler } => {
                let scope = |handler, finally| SehScope {
                    node: stmt.id,
                    handler,
                    finally,
                    openmp: false,
                    defer: false,
                };
                let leave = self.types.fresh_binding();
                self.context.seh_leaves.push(leave);
                self.context.seh_scopes.push(scope(false, false));
                let body = self.body(body);
                self.context.seh_scopes.pop();
                self.context.seh_leaves.pop();
                let handler = match handler {
                    SehHandler::Except { filter, body } => {
                        let enclosing = self.context.seh_except.replace(SehExceptScope::Filter);
                        let checked = self.checked_expression(filter);
                        if let Ok(ty) = self.types.operand_type(filter)
                            && !self.types.ctypes.is_integer(ty)
                        {
                            self.reject(filter, "filter expression has non-integral type");
                        }
                        let filter = self.built_expression(filter, checked, Vec::new());
                        self.context.seh_except = Some(SehExceptScope::Block);
                        self.context.seh_scopes.push(scope(true, false));
                        let body = self.body(body);
                        self.context.seh_scopes.pop();
                        self.context.seh_except = enclosing;
                        HirSehHandler::Except {
                            filter: filter?,
                            body: body?,
                        }
                    }
                    SehHandler::Finally(body) => {
                        let entry = self.exit_entry();
                        let enclosing = self.context.finally.replace(entry);
                        self.context.seh_scopes.push(scope(true, true));
                        let body = self.body(body);
                        self.context.seh_scopes.pop();
                        self.context.finally = enclosing;
                        HirSehHandler::Finally(body?)
                    }
                };
                Ok(Elaborated::Node(HirStmtKind::SehTry {
                    leave,
                    body: body?,
                    handler,
                }))
            }
            StmtKind::Attribute(attributes) => {
                if is_fallthrough(attributes) {
                    if !self.context.switches.is_empty() {
                        return Ok(Elaborated::Node(HirStmtKind::Fallthrough));
                    }
                    if !gcc {
                        self.reject(stmt, "fallthrough outside switch");
                    }
                }
                Ok(Elaborated::Node(HirStmtKind::Null))
            }
            StmtKind::Asm(asm) => Ok(Elaborated::Node(HirStmtKind::Asm(Box::new(
                self.asm(stmt, asm)?,
            )))),
            StmtKind::MsAsm(asm) => {
                let names = self.names;
                Ok(Elaborated::Node(HirStmtKind::MsAsm(Box::new(
                    self.types.ms_asm_node(names, asm)?,
                ))))
            }
            StmtKind::Attributed { attributes, body } => {
                if !self.types.flavor().is_gcc() && is_fallthrough(attributes) {
                    self.reject(stmt, "fallthrough attribute on a non-empty statement");
                }
                Ok(Elaborated::Inline(self.body(body)?))
            }
            StmtKind::Labeled { label, body } => {
                if !gcc {
                    self.context.labels.clear();
                }
                self.context.labels.push(label.value.clone());
                self.label_definition(label);
                let body = self.body(body);
                let binding = self
                    .names
                    .label_definitions
                    .get(&label.id)
                    .copied()
                    .ok_or(ResolveError::Internal("missing label binding"));
                Ok(Elaborated::Node(HirStmtKind::Label {
                    label: binding?,
                    name: label.value.clone(),
                    body: body?,
                }))
            }
            StmtKind::NamedBreak(label) => {
                let target = self.named_jump(stmt, label, false)?;
                Ok(Elaborated::Node(HirStmtKind::Break(target)))
            }
            StmtKind::NamedContinue(label) => {
                let target = self.named_jump(stmt, label, true)?;
                Ok(Elaborated::Node(HirStmtKind::Continue(target)))
            }
            StmtKind::Return(expr) => {
                self.omp_exit(stmt, |_| true);
                self.finally_exit(stmt, |_| true);
                self.defer_exit(stmt, |_| true, "cannot return from a defer statement");
                let checked = self.checked_expression(expr);
                let to = match self.context.returns {
                    Returns::Value(to) | Returns::Deduce(Some(to)) => Some(to),
                    Returns::Void => {
                        if let Ok(ty) = self.types.operand_type(expr)
                            && !self.types.ctypes.is_void(ty)
                            && !self.types.features().value_return_in_void
                        {
                            self.reject(stmt, "value return from void function");
                        }
                        None
                    }
                    Returns::Deduce(None) => {
                        let ty = self.types.operand_type(expr).ok();
                        if let Some(ty) = ty {
                            self.context.returns = Returns::Deduce(Some(ty));
                        }
                        ty
                    }
                    Returns::Unknown => None,
                };
                let steps = match to {
                    Some(to) => {
                        self.convert(expr, to, ConversionContext::Return);
                        self.recorded_conversion(expr, to, ConversionReason::Return)
                    }
                    None => Vec::new(),
                };
                let value = self.built_expression(expr, checked, steps)?;
                Ok(Elaborated::Node(HirStmtKind::Return(Some(value))))
            }
            StmtKind::ReturnVoid => {
                self.omp_exit(stmt, |_| true);
                self.finally_exit(stmt, |_| true);
                self.defer_exit(stmt, |_| true, "cannot return from a defer statement");
                let accepted = match self.types.flavor() {
                    CompilerFlavor::Msvc => true,
                    CompilerFlavor::Gcc => self.types.features().valueless_return_in_nonvoid,
                    _ => false,
                };
                if matches!(self.context.returns, Returns::Value(_)) && !accepted {
                    self.reject(stmt, "non-void function should return a value");
                }
                Ok(Elaborated::Node(HirStmtKind::Return(None)))
            }
            StmtKind::ComputedGoto(expr) => {
                let checked = self.checked_expression(expr);
                let mut steps = Vec::new();
                if let Ok(ty) = self.types.operand_type(expr)
                    && !self.types.ctypes.is_pointer(ty)
                {
                    if self.types.null_pointer_constant(expr) {
                        let to = self.types.void_pointer();
                        self.convert(expr, to, ConversionContext::Assign);
                        steps = self.recorded_conversion(expr, to, ConversionReason::Assign);
                    } else {
                        self.reject(stmt, "nonpointer computed goto");
                    }
                }
                let target = self.built_expression(expr, checked, steps)?;
                Ok(Elaborated::Node(HirStmtKind::ComputedGoto(target)))
            }
            StmtKind::Expr(expr) => {
                let checked = self.checked_expression(expr);
                let value = self.built_expression(expr, checked, Vec::new())?;
                Ok(Elaborated::Node(HirStmtKind::Expr(value)))
            }
            StmtKind::Null => Ok(Elaborated::Node(HirStmtKind::Null)),
            StmtKind::LocalLabelDecl(_) => Ok(Elaborated::Inline(Vec::new())),
            StmtKind::Pragma(pragma) => {
                let placement = if compound_start {
                    PragmaPlacement::CompoundStart
                } else {
                    PragmaPlacement::Misplaced
                };
                self.pragma(stmt, &pragma.kind, placement);
                Ok(Elaborated::Node(HirStmtKind::Pragma(
                    Box::new(pragma.kind.clone()),
                    placement,
                )))
            }
            StmtKind::Comment(comment) => {
                Ok(Elaborated::Node(HirStmtKind::Comment(comment.into())))
            }
        }
    }

    fn switch_statement(
        &mut self,
        stmt: &Stmt,
        labels: Vec<String>,
        discriminant: &crate::ast::Expr,
        body: &Stmt,
    ) -> Result<HirStmtKind, ResolveError> {
        let checked = self.checked_expression(discriminant);
        let mut promotion = None;
        if let Ok(ty) = self.types.operand_type(discriminant) {
            if self.types.ctypes.is_integer(ty) {
                promotion = self.types.switch_promotion(discriminant).ok();
            } else {
                self.reject(stmt, "noninteger switch discriminant");
            }
        }
        let discriminant = match promotion {
            Some(step) => self.built_expression(discriminant, checked, vec![step]),
            None => checked.and(Err(ResolveError::Internal(
                "noninteger switch discriminant",
            ))),
        };
        let id = self.types.fresh_binding();
        self.context.break_targets.push(id);
        self.context.switches.push(SwitchTarget {
            id,
            promoted: promotion.map(|step| step.to),
        });
        let body = self.named_target(id, labels, false, body);
        self.context.switches.pop();
        self.context.break_targets.pop();
        Ok(HirStmtKind::Switch {
            id,
            discriminant: discriminant?,
            body: body?,
        })
    }

    fn selection_declaration(
        &mut self,
        stmt: &Stmt,
        group: std::sync::Arc<crate::sema::hir::DeclGroup>,
        selection: HirStmtKind,
    ) -> Result<Elaborated, ResolveError> {
        let declaration = self.add_statement(stmt, HirStmtKind::Declaration(group))?;
        let selection = self.add_statement(stmt, selection)?;
        Ok(Elaborated::Node(HirStmtKind::Compound(vec![
            declaration,
            selection,
        ])))
    }

    fn exit_entry(&self) -> FinallyEntry {
        FinallyEntry {
            loops: self.context.continue_targets.len(),
            breakables: self.context.break_targets.len(),
            named_targets: self.context.named_targets.len(),
            switches: self.context.switches.len(),
            seh_try_bodies: self.context.seh_leaves.len(),
        }
    }

    fn defer_exit(
        &mut self,
        stmt: &Stmt,
        leaves: impl Fn(FinallyEntry) -> bool,
        message: &'static str,
    ) {
        if self.context.defer.is_some_and(leaves) {
            self.reject(stmt, message);
        }
    }

    fn omp_exit(&mut self, stmt: &Stmt, leaves: impl Fn(FinallyEntry) -> bool) {
        if self.context.omp_region.is_some_and(leaves) {
            self.reject(stmt, OMP_BRANCH);
        }
    }

    fn omp_region(
        &mut self,
        stmt: &Stmt,
        directive: &Span<OmpDirective>,
        body: &Stmt,
    ) -> Result<OmpStatement, ResolveError> {
        let mut listed = HashSet::new();
        let mut private = Vec::new();
        let mut num_threads = None;
        let mut condition = None;
        let mut schedule = None;
        let mut nowait = false;
        for clause in &directive.value.clauses {
            match &clause.value {
                OmpClause::DataSharing { sharing, variables } => {
                    for variable in variables {
                        self.omp_variable(*sharing, variable, &mut listed);
                        if *sharing != OmpDataSharing::Shared {
                            private.push(self.omp_private(variable, *sharing));
                        }
                    }
                }
                OmpClause::NumThreads(value) => {
                    self.expression(value);
                    let unsigned = self.types.ctypes.unsigned_int();
                    if let Ok(ty) = self.types.operand_type(value) {
                        if self.types.ctypes.is_integer(ty) {
                            self.convert(value, unsigned, ConversionContext::Cast);
                        } else {
                            self.reject(value, "`num_threads` expression must have integral type");
                        }
                    }
                    num_threads = Some(self.recorded_operand(value, unsigned));
                }
                OmpClause::If(value) => condition = Some(self.condition(value)),
                OmpClause::Schedule(clause) => {
                    let chunk = clause.chunk.as_ref().map(|chunk| self.omp_chunk(chunk));
                    schedule = Some((clause.kind, clause.modifier, chunk));
                }
                OmpClause::Collapse(value) => {
                    if self.types.flavor().is_msvc() {
                        self.types
                            .warn(Warning::Openmp, "OpenMP collapse clause ignored", value);
                    } else {
                        self.expression(value);
                    }
                }
                OmpClause::Nowait => nowait = true,
                OmpClause::Default(_) => {}
            }
        }
        let nest = omp_loop_nest(body, directive.value.associated_loops);
        for nested in &nest {
            let StmtKind::For { init, .. } = &nested.value else {
                continue;
            };
            if let Some((target, _)) = crate::sema::openmp::assigned_variable(init.as_deref())
                && let Some(copy) = self.types.references.get(&target.id).copied()
                && let Some(original) = self.names.openmp_iteration_copies.get(&copy)
                && let Some(ty) = self.types.entities.ty(original)
            {
                self.types.entities.declare(copy, ty, false);
            }
        }
        let default_none = directive
            .value
            .clauses
            .iter()
            .any(|clause| matches!(clause.value, OmpClause::Default(OmpDefault::None)));
        if default_none {
            let names = self.names;
            for reference in names
                .openmp_outer_references
                .get(&stmt.id)
                .into_iter()
                .flatten()
                .filter(|reference| !listed.contains(&reference.value))
            {
                let name = &names.bindings[reference.value.0 as usize].name;
                self.errors.push(error(
                    reference.provenance,
                    reference.expansion,
                    format!(
                        "variable `{name}` must have explicitly specified data-sharing attributes"
                    ),
                ));
            }
        }
        let entry = self.exit_entry();
        let enclosing = self.context.omp_region.replace(entry);
        let loop_breakables =
            (!nest.is_empty()).then(|| entry.breakables + 1..=entry.breakables + nest.len());
        let enclosing_loop = std::mem::replace(&mut self.context.omp_loop, loop_breakables);
        self.context.seh_scopes.push(SehScope::openmp(stmt.id));
        let built = self.body(body);
        self.context.seh_scopes.pop();
        self.context.omp_loop = enclosing_loop;
        self.context.omp_region = enclosing;
        let mut loops = Vec::new();
        let mut failed = None;
        for nested in &nest {
            let outer: Vec<BindingId> = loops
                .iter()
                .map(|canonical: &OmpCanonicalLoop| canonical.variable)
                .collect();
            match self.omp_canonical_loop(nested, &outer) {
                Ok(canonical) => loops.push(canonical),
                Err(error) => {
                    failed.get_or_insert(error);
                }
            }
        }
        let kind = directive.value.kind;
        let parallel = kind
            .is_parallel()
            .then(|| -> Result<OmpParallelClauses, ResolveError> {
                Ok(OmpParallelClauses {
                    num_threads: num_threads.transpose()?,
                    condition: condition.transpose()?,
                    outer: self
                        .names
                        .openmp_outer_references
                        .get(&stmt.id)
                        .into_iter()
                        .flatten()
                        .map(|reference| reference.value)
                        .collect(),
                })
            })
            .transpose()?;
        let mut private = private.into_iter().collect::<Result<Vec<_>, _>>()?;
        let parallel = match parallel {
            Some(clauses) if !kind.is_loop() => {
                return Ok(OmpStatement {
                    shape: OmpShape::Parallel(clauses),
                    private,
                    body: built?,
                });
            }
            parallel => parallel,
        };
        if nest.len() < directive.value.associated_loops {
            return Err(ResolveError::Unimplemented(
                "imperfectly nested OpenMP collapse loops",
            ));
        }
        if let Some(error) = failed {
            return Err(error);
        }
        let innermost = nest.last().ok_or(ResolveError::Internal(
            "OpenMP loop directive without a loop",
        ))?;
        let (id, body) = match self.hir_for(innermost)? {
            HirStmtKind::For { id, body, .. } => (id, body),
            _ => return Err(ResolveError::Internal("OpenMP loop nest is not a for loop")),
        };
        private.retain(|private| {
            !loops
                .iter()
                .any(|canonical| canonical.variable == private.copy)
        });
        let schedule = schedule
            .map(|(kind, modifier, chunk)| -> Result<_, ResolveError> {
                Ok(OmpScheduleClause {
                    kind,
                    modifier,
                    chunk: chunk.transpose()?,
                })
            })
            .transpose()?;
        let nest = OmpLoopNest {
            id,
            schedule,
            nowait,
            loops,
        };
        Ok(OmpStatement {
            shape: match parallel {
                Some(clauses) => OmpShape::ParallelFor(clauses, nest),
                None => OmpShape::For(nest),
            },
            private,
            body,
        })
    }

    fn hir_for(&self, statement: &Stmt) -> Result<HirStmtKind, ResolveError> {
        let id = self
            .for_loops
            .get(&statement.id)
            .ok_or(ResolveError::Internal(
                "OpenMP loop without a HIR statement",
            ))?
            .clone()?;
        Ok(self.types.hir[id].kind.clone())
    }

    fn recorded_operand(&mut self, expr: &Expr, to: QualType) -> Result<ExprId, ResolveError> {
        let steps = self.recorded_conversion(expr, to, ConversionReason::Explicit);
        self.types
            .operand_id(expr, steps)
            .map_err(|error| error.at(expr.expansion))
    }

    fn omp_chunk(&mut self, chunk: &Expr) -> Result<ExprId, ResolveError> {
        self.expression(chunk);
        let long = self.types.ctypes.long();
        if let Ok(ty) = self.types.operand_type(chunk) {
            if self.types.ctypes.is_integer(ty) {
                let target = self.types.fold_target();
                if self
                    .types
                    .constant_value(chunk)
                    .ok()
                    .and_then(|value| crate::sema::fold::integer_constant(&value, target))
                    .is_some_and(|value| value.sign() != Sign::Plus)
                {
                    self.types
                        .warn(Warning::Openmp, "chunk size value must be positive", chunk);
                }
                self.convert(chunk, long, ConversionContext::Cast);
            } else {
                self.reject(chunk, "chunk size expression must have integral type");
            }
        }
        self.recorded_operand(chunk, long)
    }

    fn omp_private(
        &mut self,
        variable: &Expr,
        sharing: OmpDataSharing,
    ) -> Result<OmpPrivateVariable, ResolveError> {
        let ExprKind::Identifier(name) = &variable.value else {
            return Err(ResolveError::Internal(
                "OpenMP clause variable is not a name",
            ));
        };
        let original = self
            .types
            .references
            .get(&variable.id)
            .copied()
            .ok_or_else(|| ResolveError::MissingExpressionBinding(name.clone()))?;
        let copy = *self
            .names
            .declarations
            .get(&variable.id)
            .ok_or(ResolveError::Internal("OpenMP private copy not declared"))?;
        let ty = self
            .types
            .entities
            .ty(&original)
            .ok_or(ResolveError::Internal(
                "OpenMP privatized variable has no type",
            ))?;
        Ok(OmpPrivateVariable {
            original,
            copy,
            name: name.clone(),
            ty,
            firstprivate: sharing == OmpDataSharing::Firstprivate,
        })
    }

    fn omp_canonical_loop(
        &mut self,
        statement: &Stmt,
        outer: &[BindingId],
    ) -> Result<OmpCanonicalLoop, ResolveError> {
        let references = &self.types.references;
        let declarations = &self.types.declarations;
        let canonical = crate::sema::openmp::canonical_loop(
            statement,
            |expr| references.get(&expr.id).copied(),
            |declarator| declarations.get(&declarator.id).copied(),
        );
        let canonical = match canonical {
            Ok(canonical) => canonical,
            Err(failure) => {
                let message = ResolveError::Rejected(failure.message).to_string();
                self.errors.push(match failure.expr {
                    Some(expr) => error(expr.provenance, expr.expansion, message),
                    None => error(failure.at.provenance, failure.at.expansion, message),
                });
                return Err(ResolveError::Internal(failure.message));
            }
        };
        if crate::sema::openmp::mentions(
            canonical.upper,
            &self.types.references,
            &[canonical.variable],
        ) {
            self.reject(
                canonical.upper,
                "condition expression refers to iteration variable",
            );
        }
        let ty = self
            .types
            .entities
            .ty(&canonical.variable)
            .ok_or(ResolveError::Internal(
                "OpenMP iteration variable has no type",
            ))?;
        let name = self.names.bindings[canonical.variable.0 as usize]
            .name
            .clone();
        if !self.types.ctypes.is_integer(ty) && !self.types.ctypes.is_pointer(ty) {
            self.errors.push(error(
                statement.provenance,
                statement.expansion,
                format!("invalid type for iteration variable `{name}`"),
            ));
            return Err(ResolveError::Internal(
                "invalid type for an OpenMP iteration variable",
            ));
        }
        let ty = self.types.ctypes.unqualified(ty);
        self.convert(canonical.lower, ty, ConversionContext::Cast);
        self.convert(canonical.upper, ty, ConversionContext::Cast);
        let step_type = crate::sema::openmp::step_type(self.types, ty);
        let mut integer_step = true;
        if let Some(step) = canonical.step {
            match self.types.operand_type(step) {
                Ok(step_ty) if self.types.ctypes.is_integer(step_ty) => {
                    self.convert(step, step_type, ConversionContext::Cast);
                }
                Ok(_) => {
                    integer_step = false;
                    if !self.types.flavor().is_msvc() {
                        self.reject(step, "invalid increment expression in OpenMP `for` loop");
                    }
                }
                Err(error) => return Err(error.at(step.expansion)),
            }
        }
        let bounds = [Some(canonical.lower), Some(canonical.upper), canonical.step];
        if bounds
            .into_iter()
            .flatten()
            .any(|expr| crate::sema::openmp::mentions(expr, &self.types.references, outer))
        {
            return Err(ResolveError::Unimplemented(
                "non-rectangular OpenMP loop nest",
            ));
        }
        if !integer_step {
            return Err(ResolveError::Unimplemented(
                "OpenMP loop step that is not an integer",
            ));
        }
        let HirStmtKind::For { init, .. } = self.hir_for(statement)? else {
            return Err(ResolveError::Internal("OpenMP loop nest is not a for loop"));
        };
        let StmtKind::For { init: ast_init, .. } = &statement.value else {
            return Err(ResolveError::Internal("OpenMP loop nest is not a for loop"));
        };
        let start = match ast_init.as_deref().map(|init| &init.value) {
            Some(StmtKind::Decl(_)) => OmpLoopStart::Declared(init),
            _ => OmpLoopStart::Assigned(self.recorded_operand(canonical.lower, ty)?),
        };
        Ok(OmpCanonicalLoop {
            site: Site::new(statement),
            variable: canonical.variable,
            name,
            ty,
            start,
            compare: canonical.compare,
            upper: self.recorded_operand(canonical.upper, ty)?,
            step: canonical
                .step
                .map(|step| self.recorded_operand(step, step_type))
                .transpose()?,
            step_type,
            decrement: canonical.decrement,
        })
    }

    fn omp_variable(
        &mut self,
        sharing: OmpDataSharing,
        variable: &Expr,
        listed: &mut HashSet<BindingId>,
    ) {
        let ExprKind::Identifier(name) = &variable.value else {
            return;
        };
        let Some(&original) = self.types.references.get(&variable.id) else {
            return;
        };
        let reject = |message: String| error(variable.provenance, variable.expansion, message);
        let kind = self
            .names
            .bindings
            .get(original.0 as usize)
            .map(|binding| binding.kind);
        if !matches!(kind, Some(BindingKind::Object | BindingKind::Parameter)) {
            let clause = sharing.spelling();
            self.errors.push(reject(format!(
                "`{name}` is not a variable in clause `{clause}`"
            )));
            return;
        }
        if !listed.insert(original) {
            self.errors.push(reject(format!(
                "`{name}` appears more than once in data-sharing clauses"
            )));
            return;
        }
        if sharing == OmpDataSharing::Shared {
            return;
        }
        let Some(ty) = self.types.entities.ty(&original) else {
            return;
        };
        let message = if sharing == OmpDataSharing::Private && self.types.ctypes.quals(ty).is_const
        {
            Some(format!(
                "const-qualified variable `{name}` cannot be private"
            ))
        } else if self.types.ctypes.is_void(ty) || self.types.is_incomplete_record(ty) {
            Some(format!(
                "variable `{name}` in a privatizing clause has incomplete type"
            ))
        } else if self.types.ctypes.is_variably_modified(ty) {
            Some(format!(
                "privatizing variable-length array `{name}` is not supported yet"
            ))
        } else {
            None
        };
        if let Some(message) = message {
            self.errors.push(reject(message));
        } else if let Some(&copy) = self.names.declarations.get(&variable.id) {
            self.types.entities.declare(copy, ty, false);
        }
    }

    fn finally_exit(&mut self, stmt: &Stmt, leaves: impl Fn(FinallyEntry) -> bool) {
        if self.context.finally.is_some_and(leaves) {
            self.jump_out_of_finally(stmt);
        }
    }

    fn jump_out_of_finally<T>(&mut self, stmt: &Span<T>) {
        self.types.warn(
            Warning::JumpSehFinally,
            "jump out of __finally block has undefined behavior",
            stmt,
        );
    }

    pub(super) fn seh_goto_scopes(&mut self) {
        for goto in std::mem::take(&mut self.context.seh_gotos) {
            if let Some(target) = self.context.label_scopes.get(&goto.label).cloned() {
                self.seh_goto(&goto.at, &goto.scopes, &target);
            }
        }
    }

    fn seh_goto(&mut self, stmt: &Span<()>, current: &[SehScope], target: &[SehScope]) {
        let common = current
            .iter()
            .zip(target)
            .take_while(|(a, b)| a == b)
            .count();
        let leaves_finally = current[common..].iter().any(|scope| scope.finally);
        let enters_scope = common < target.len();
        let crosses_defer = current[common..]
            .iter()
            .chain(&target[common..])
            .any(|scope| scope.defer);
        if current[common..]
            .iter()
            .chain(&target[common..])
            .any(|scope| scope.openmp)
        {
            return self.reject(stmt, OMP_BRANCH);
        }
        if leaves_finally {
            self.jump_out_of_finally(stmt);
        }
        if enters_scope || crosses_defer {
            self.reject(stmt, "cannot jump from this goto statement to its label");
        }
    }

    fn loop_body(&mut self, id: BindingId, labels: Vec<String>, body: &Stmt) -> Built {
        self.context.continue_targets.push(id);
        self.context.break_targets.push(id);
        let body = self.named_target(id, labels, true, body);
        self.context.break_targets.pop();
        self.context.continue_targets.pop();
        body
    }

    fn named_target(
        &mut self,
        id: BindingId,
        labels: Vec<String>,
        is_loop: bool,
        body: &Stmt,
    ) -> Built {
        if labels.is_empty() {
            return self.body(body);
        }
        self.context.named_targets.push(NamedTarget {
            labels,
            id,
            is_loop,
        });
        let body = self.body(body);
        self.context.named_targets.pop();
        body
    }

    fn named_jump(
        &mut self,
        stmt: &Stmt,
        label: &Span<String>,
        is_continue: bool,
    ) -> Result<BindingId, ResolveError> {
        let position = self
            .context
            .named_targets
            .iter()
            .rposition(|target| target.labels.contains(&label.value));
        let target = position.map(|position| &self.context.named_targets[position]);
        let message = match target {
            Some(target) if !is_continue || target.is_loop => {
                let id = target.id;
                if let Some(position) = position {
                    self.omp_exit(stmt, |entry| position < entry.named_targets);
                    self.finally_exit(stmt, |entry| position < entry.named_targets);
                    self.defer_exit(
                        stmt,
                        |entry| position < entry.named_targets,
                        if is_continue {
                            "cannot continue loop outside of enclosing defer statement"
                        } else {
                            "cannot break out of a defer statement"
                        },
                    );
                }
                return Ok(id);
            }
            Some(_) => format!(
                "`continue` label `{}` names a switch, not a loop",
                label.value
            ),
            None if is_continue => {
                format!(
                    "`continue` label `{}` does not name an enclosing loop",
                    label.value
                )
            }
            None => format!(
                "`break` label `{}` does not name an enclosing loop or switch",
                label.value
            ),
        };
        self.errors
            .push(error(label.provenance, label.expansion, message));
        Err(ResolveError::Internal("unresolved named jump"))
    }

    fn asm(&mut self, stmt: &Stmt, asm: &GnuAsm) -> Result<AsmStatement, ResolveError> {
        let Some(operands) = &asm.operands else {
            return self.types.asm_node(asm, Vec::new());
        };
        let flavor = self.types.flavor();
        for (operand, output) in operands
            .outputs
            .iter()
            .map(|operand| (operand, true))
            .chain(operands.inputs.iter().map(|operand| (operand, false)))
        {
            self.expression(&operand.expr);
            let result = self.types.asm_operand_rule(operand, output);
            self.report(&operand.expr, result);
        }
        if !flavor.is_msvc() {
            if let Some((loc, message)) = asm_operand_error(operands, flavor) {
                self.errors.push(error(stmt.provenance, loc, message));
            } else if let Some(output) = operands.outputs.iter().find(|output| {
                self.types
                    .typed(&output.expr)
                    .is_ok_and(|typed| !typed.lvalue)
            }) {
                if flavor.is_gcc() {
                    self.reject(stmt, "lvalue required in 'asm' statement");
                } else {
                    self.reject(&output.expr, "invalid lvalue in asm output");
                }
            }
            let mut operand_names = HashSet::new();
            for label in &operands.labels {
                if !operand_names.insert(label.value.as_str()) {
                    self.errors.push(error(
                        label.provenance,
                        label.expansion,
                        format!("duplicate use of asm operand name \"{}\"", label.value),
                    ));
                }
            }
        }
        let labels: Vec<_> = operands
            .labels
            .iter()
            .map(|label| (label.clone(), self.types.references.get(&label.id).copied()))
            .collect();
        let bindings = labels
            .iter()
            .map(|(_, binding)| binding.ok_or(ResolveError::Internal("missing asm label binding")))
            .collect::<Result<Vec<_>, _>>();
        if !flavor.is_msvc() && !labels.is_empty() {
            self.context.asm_gotos.push(AsmGoto {
                at: stmt.derive(()),
                scope: self.context.statement_expressions.clone(),
                labels,
            });
        }
        self.types.asm_node(asm, bindings?)
    }

    pub(super) fn asm_goto_scopes(&mut self) {
        for goto in std::mem::take(&mut self.context.asm_gotos) {
            let mut invalid_jump_scope = false;
            for (label, binding) in &goto.labels {
                match binding.and_then(|binding| self.context.asm_label_scopes.get(&binding)) {
                    None => self.errors.push(error(
                        label.provenance,
                        label.expansion,
                        format!("use of undeclared label '{}'", label.value),
                    )),
                    Some(scope) if !goto.scope.starts_with(scope) => invalid_jump_scope = true,
                    Some(_) => {}
                }
            }
            if invalid_jump_scope {
                self.errors.push(error(
                    goto.at.provenance,
                    goto.at.expansion,
                    "cannot jump from this asm goto statement to one of its possible targets",
                ));
            }
        }
    }

    fn condition(&mut self, condition: &Expr) -> Result<ExprId, ResolveError> {
        let checked = self.checked_condition(condition);
        self.built_expression(condition, checked, Vec::new())
    }

    pub(super) fn checked_condition(&mut self, condition: &Expr) -> Result<(), ResolveError> {
        let checked = self.checked_expression(condition);
        if let Ok(ty) = self.types.operand_type(condition)
            && !self.types.ctypes.is_scalar(ty)
        {
            self.reject(condition, "non-scalar condition");
        }
        checked
    }

    fn case_value(
        &mut self,
        label: &Stmt,
        switch: Option<SwitchTarget>,
        slot: Slot,
        value: &Expr,
    ) -> Result<ExprId, ResolveError> {
        let checked = self.checked_expression(value);
        if self
            .types
            .folded_integer(value)
            .is_err_and(|error| error.is_rejection())
        {
            self.reject(label, "nonconstant case expression");
        }
        let promoted = switch
            .and_then(|switch| switch.promoted)
            .ok_or(ResolveError::Internal("case value without a switch type"));
        let steps = promoted.and_then(|to| self.types.case_steps(label, slot, value, to));
        if let Err(error) = &steps {
            self.report(label, Err::<(), _>(error.clone()));
        }
        self.built_expression(value, checked, steps?)
    }
}
