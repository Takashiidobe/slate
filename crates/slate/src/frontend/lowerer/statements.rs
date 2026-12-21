use super::*;

impl FunctionLowerer<'_, '_> {
    pub(super) fn lower_known_if(
        &mut self,
        condition: bool,
        then_body: &[Span<ir::Statement>],
        else_body: Option<&[Span<ir::Statement>]>,
    ) -> Result<Stmt> {
        let body = if condition {
            then_body
        } else {
            else_body.unwrap_or_default()
        };
        if body.is_empty() {
            return Ok(Stmt::Block(rust::Block::default()));
        }
        Ok(Stmt::Scope {
            body: self.lower_statement_list(body)?,
        })
    }

    pub(super) fn break_label(&self, id: BindingId) -> rust::Label {
        rust::Label::new(format!("__slate_break_{}", self.local_index(id)))
    }

    pub(super) fn continue_label(&self, id: BindingId) -> rust::Label {
        rust::Label::new(format!("__slate_continue_{}", self.local_index(id)))
    }

    fn loop_label(&self, id: BindingId, body: &mut [Stmt]) -> Option<rust::Label> {
        let label = self.break_label(id);
        structure::label_needed(body, &label).then_some(label)
    }

    fn push_continue_block(&self, into: &mut Vec<Stmt>, id: BindingId, body: Vec<Stmt>) {
        structure::push_labeled(into, self.continue_label(id), body);
    }

    pub(super) fn lower_assignment(&mut self, place: &ir::Place, value: Expr) -> Result<Stmt> {
        if let Some(bits) = self.bf16_lane_bits(place) {
            return self.lower_assignment(&bits, bfloat16::bf16_to_bits(value));
        }
        if let Some(store) = self.lower_heap_store(place, &value) {
            return Ok(store);
        }
        if place.access.volatile {
            if let Some(write) = self.bit_unit_write(place, value.clone(), true)? {
                return Ok(write);
            }
            self.reject_unaligned_volatile(place)?;
            return Ok(Stmt::Expr(unsafe_op(Expr::Call {
                func: Box::new(Expr::var("core::ptr::write_volatile".into())),
                args: vec![self.lower_address(place, true)?, value],
                binding: CallBinding::Generated,
                unsafe_: rust::Unsafe(true),
            })));
        }
        if let Some(swizzle) = self.lower_swizzle_write(place, &value)? {
            return Ok(swizzle);
        }
        if let Some(lane) = self.lower_lane_write(place, &value)? {
            return Ok(lane);
        }
        if let Some(erased) = self.erased_ancestor(place)? {
            let operand = self.next_temp();
            let pointer = self.next_temp();
            let address = self.lower_address(erased, true)?;
            let (copy, assignment) = self.with_erased_copy(erased, |lowerer| {
                lowerer.lower_assignment(place, Expr::var(operand.as_str().into()))
            })?;
            let pointer_var = || Expr::var(pointer.as_str().into());
            return Ok(Stmt::Scope {
                body: vec![
                    Stmt::local(
                        rust::LocalOrigin::Synthetic,
                        operand.clone(),
                        false,
                        None,
                        Some(value),
                    ),
                    Stmt::local(
                        rust::LocalOrigin::Synthetic,
                        pointer.clone(),
                        false,
                        None,
                        Some(address),
                    ),
                    Stmt::local(
                        rust::LocalOrigin::Synthetic,
                        copy.clone(),
                        true,
                        None,
                        Some(Expr::MethodCall {
                            recv: Box::new(pointer_var()),
                            method: "read_unaligned".into(),
                            args: Vec::new(),
                            unsafe_: rust::Unsafe(true),
                        }),
                    ),
                    assignment,
                    Stmt::Expr(Expr::MethodCall {
                        recv: Box::new(pointer_var()),
                        method: "write_unaligned".into(),
                        args: vec![Expr::var(copy.as_str().into())],
                        unsafe_: rust::Unsafe(true),
                    }),
                ],
            });
        }
        if let Some(address) = self.erased_field_address(place, true)? {
            return Ok(Stmt::Expr(Expr::MethodCall {
                recv: Box::new(address),
                method: "write_unaligned".into(),
                args: vec![value],
                unsafe_: rust::Unsafe(true),
            }));
        }
        if let Some(unaligned) = self.lower_unaligned_write(place, &value)? {
            return Ok(unaligned);
        }
        if self.bit_unit_in_packed(place)
            && let Some(write) = self.bit_unit_write(place, value.clone(), false)?
        {
            return Ok(write);
        }
        let assignment = match self.bit_field_accessor(place, "set")? {
            Some((storage, setter)) if only_reads(&value) => Stmt::Expr(Expr::MethodCall {
                recv: Box::new(storage),
                method: setter,
                args: vec![value],
                unsafe_: rust::Unsafe(false),
            }),
            Some((storage, setter)) => {
                let operand = self.next_temp();
                Stmt::Scope {
                    body: vec![
                        Stmt::local(
                            rust::LocalOrigin::Synthetic,
                            operand.clone(),
                            false,
                            None,
                            Some(value),
                        ),
                        Stmt::Expr(Expr::MethodCall {
                            recv: Box::new(storage),
                            method: setter,
                            args: vec![Expr::var(operand.into())],
                            unsafe_: rust::Unsafe(false),
                        }),
                    ],
                }
            }
            None => Stmt::Assign {
                target: self.lower_place(place)?,
                value: if self.support_scalar_field(place) {
                    Expr::cast(value, rust::Type::Custom("_".into()))
                } else {
                    value
                },
            },
        };
        Ok(assignment)
    }

    fn lower_statement_node(
        &mut self,
        statement: &slate_parser::ast::Span<ir::Statement>,
    ) -> Result<Stmt> {
        if let Some(action) = self.tables.facts.guarded_heap_statement(statement.id) {
            return self.lower_guarded_heap(&statement.value, action);
        }
        if let Some(lowered) = self.lower_heap_statement(statement)? {
            return Ok(lowered);
        }
        Ok(match &statement.value {
            ir::Statement::Comment(comment) => {
                self.dependencies.emitted_comments.insert(statement.id);
                Stmt::Comment(comments::comment(comment))
            }
            ir::Statement::Temporary {
                id,
                initializer: Some(initializer),
                ..
            } if let Some((pointer, amount)) = self.element_view(initializer) => {
                self.views
                    .insert(*id, (pointer, amount.clone(), initializer.clone()));
                Stmt::Block(rust::Block::default())
            }
            ir::Statement::Temporary { id, .. } if self.unread_capture(*id) => {
                Stmt::Block(rust::Block::default())
            }
            ir::Statement::Temporary {
                id,
                ty,
                initializer,
                ..
            } => Stmt::local(
                rust::LocalOrigin::Synthetic,
                self.binding_name(*id),
                self.binding_requires_mut(*id),
                Some(self.lower_binding_type(ty, *id)?),
                initializer
                    .as_ref()
                    .map(|value| self.lower_value_as(value, self.tables.representation(*id)))
                    .transpose()?,
            ),
            ir::Statement::Let(variable) if self.range_index(variable.id) => {
                let ty = self.lower_binding_type(&variable.ty, variable.id)?;
                self.range_lets.insert(
                    variable.id,
                    (self.binding_name(variable.id), ty, variable.ty.clone()),
                );
                Stmt::Block(rust::Block::default())
            }
            ir::Statement::Let(variable) if self.switch_lets.contains(&variable.id) => {
                match &variable.initializer {
                    Some(value) => {
                        let place = ir::Place::new(
                            variable.ty.clone(),
                            PlaceKind::Binding(variable.id),
                            variable.access,
                        );
                        let value = self.lower_value_into(&place, value)?;
                        self.lower_assignment(&place, value)?
                    }
                    None => Stmt::Block(rust::Block::default()),
                }
            }
            ir::Statement::Let(variable) if variable.byref => self.lower_byref_let(variable)?,
            ir::Statement::Let(variable)
                if let Some(initializer) = &variable.initializer
                    && self.array_alias(variable.id) =>
            {
                self.array_aliases.insert(variable.id, initializer.clone());
                Stmt::Block(rust::Block::default())
            }
            ir::Statement::Let(variable) if self.tables.variably_modified(&variable.ty) => {
                self.lower_vla_let(variable)?
            }
            ir::Statement::Let(variable) => {
                if variable.register.is_some() {
                    self.register_locals.insert(variable.id);
                }
                if let Some(local) = self.string_local(variable.id) {
                    let (ty, init) = match local {
                        LocalString::Str(text) => (
                            rust::Type::Ref {
                                mutable: false,
                                inner: Box::new(rust::Type::Custom("str".into())),
                            },
                            Expr::Str(text),
                        ),
                        LocalString::CStr(bytes) => (borrows::c_string_type(), Expr::CStr(bytes)),
                    };
                    return Ok(Stmt::local(
                        rust::LocalOrigin::Source,
                        self.binding_name(variable.id),
                        false,
                        Some(ty),
                        Some(init),
                    ));
                }
                if let Some(owned) = self.lower_owned_let(variable)? {
                    return Ok(owned);
                }
                let atomic_array = self
                    .tables
                    .atomic_array_align(&variable.ty, variable.access.atomic)
                    .is_some();
                let alignment = self.tables.over_alignment_for(
                    &variable.ty,
                    variable.alignment,
                    variable.access.atomic,
                );
                if let Some(borrow) = self.borrow_of(variable.id) {
                    if let Some(initializer) = &variable.initializer
                        && alignment.is_none()
                        && variable.register.is_none()
                    {
                        let name = self.binding_name(variable.id);
                        let mutable = self.binding_requires_mut(variable.id);
                        let ty = self.borrow_type(&variable.ty, borrow)?;
                        let init = self.lower_borrow(initializer, borrow)?;
                        return Ok(initialized_let(initializer, name, mutable, ty, init));
                    }
                    self.unborrowed.insert(variable.id);
                }
                if alignment.is_some() {
                    self.aligned_locals.insert(variable.id);
                }
                let in_place_members = match variable.initializer.as_ref() {
                    Some(ir::Value {
                        ty,
                        node:
                            Span {
                                value: ValueKind::Aggregate { members, .. },
                                ..
                            },
                    }) if !atomic_array
                        && self.zeroes_variable_padding(variable)
                        && !matches!(self.tables.resolve_type(ty), ir::Type::Vector { .. }) =>
                    {
                        Some(members)
                    }
                    _ => None,
                };
                let outer = self.declaring.replace(Some((variable.id, false)));
                let init = variable
                    .initializer
                    .as_ref()
                    .filter(|_| in_place_members.is_none())
                    .map(|value| self.lower_initializer(variable.id, value))
                    .transpose();
                let self_referential = matches!(self.declaring.replace(outer), Some((_, true)));
                let mut init = init?;
                let self_initializer = init.take_if(|_| self_referential);
                let auto_value = match variable.auto_init {
                    Some(auto) if init.is_none() && self_initializer.is_none() => {
                        self.auto_init_value(&variable.ty, auto)?
                    }
                    _ => None,
                };
                let auto_value = match auto_value {
                    Some(value) => {
                        let arch = self.tables.representation(variable.id);
                        Some(self.convert_arch(value, &variable.ty, None, arch)?)
                    }
                    None => None,
                };
                let auto_init = variable.auto_init.filter(|_| auto_value.is_none());
                let init = init.or(auto_value);
                let init = Some(match init {
                    Some(init) => init,
                    None => match self.tables.representation(variable.id) {
                        Some(arch) if slate_analysis::stdarch::tuple_element(arch).is_some() => {
                            values::zeroed()
                        }
                        arch => {
                            let zero = self.zero_value(&variable.ty)?;
                            self.convert_arch(zero, &variable.ty, None, arch)?
                        }
                    },
                });
                let ty = self.lower_binding_type(&variable.ty, variable.id)?;
                let ty = if atomic_array {
                    self.wrap_atomic_array(&variable.ty, ty)?
                } else {
                    ty
                };
                let init = if atomic_array && variable.initializer.is_none() {
                    Some(
                        self.atomic_array_zero(&variable.ty, &ty)
                            .unwrap_or_else(values::zeroed),
                    )
                } else {
                    init
                };
                let (ty, init) = match alignment {
                    Some(wrapper) => (
                        self.align_wrapped(&variable.name, wrapper, ty)?,
                        init.map(|init| align_wrap(wrapper, init)),
                    ),
                    None => (ty, init),
                };
                let in_place_fill = match in_place_members {
                    Some(members) => {
                        let base = self.lower_binding(variable.id);
                        let mut stmts = Vec::new();
                        self.fill_aggregate(&variable.ty, members, &base, true, &mut stmts)?;
                        if let Some(clear) =
                            self.clear_padding_at(self.local_bytes(variable.id), &variable.ty)
                        {
                            stmts.push(Stmt::Expr(clear));
                        }
                        Some(Stmt::Expr(Expr::Block(Box::new(rust::Block {
                            stmts,
                            tail: None,
                        }))))
                    }
                    None => None,
                };
                if let Some(value) = self_initializer {
                    let place = ir::Place::new(
                        variable.ty.clone(),
                        PlaceKind::Binding(variable.id),
                        variable.access,
                    );
                    self.after_declaration = Some(self.lower_assignment(&place, value)?);
                } else if let Some(fill) = in_place_fill {
                    self.after_declaration = Some(fill);
                } else if self.zeroes_variable_padding(variable)
                    && let Some(clear) =
                        self.clear_padding_at(self.local_bytes(variable.id), &variable.ty)
                {
                    self.after_declaration = Some(Stmt::Expr(clear));
                } else if let Some(auto) = auto_init {
                    let writes = self.auto_init_writes(
                        &variable.ty,
                        auto,
                        self.local_bytes(variable.id),
                        true,
                    )?;
                    if !writes.is_empty() {
                        self.after_declaration = Some(Stmt::Block(rust::Block {
                            stmts: writes,
                            tail: None,
                        }));
                    }
                }
                let name = self.binding_name(variable.id);
                if variable.initializer.is_none()
                    && self.after_declaration.is_none()
                    && alignment.is_none()
                    && !self.dispatch_bindings.contains(&variable.id)
                    && !self.unborrowed.contains(&variable.id)
                    && self
                        .tables
                        .facts
                        .binding(variable.id)
                        .is_some_and(|facts| facts.sunk)
                {
                    self.sunk_lets
                        .insert(variable.id, (name, ty, variable.ty.clone()));
                    return Ok(Stmt::Block(rust::Block::default()));
                }
                let mutable =
                    self.after_declaration.is_some() || self.binding_requires_mut(variable.id);
                let spelling = match alignment {
                    Some(_) => rust::Spelling::default(),
                    None => types::type_spelling(
                        &self.tables.c_types.types,
                        self.tables.c_types.bindings.get(&variable.id).copied(),
                        &ty,
                    ),
                };
                let init = match (&variable.initializer, init) {
                    (Some(initializer), Some(init)) => {
                        return Ok(initialized_let(initializer, name, mutable, ty, init)
                            .with_spelling(spelling));
                    }
                    (_, init) => init,
                };
                let uninitialized = variable.initializer.is_none()
                    && variable.auto_init.is_none()
                    && variable.cleanup.is_none()
                    && self.after_declaration.is_none();
                if uninitialized && init.is_some() {
                    let facts = self.tables.facts.binding(variable.id);
                    let exposed = facts
                        .and_then(|facts| facts.mutability.as_ref())
                        .map(|mutability| mutability.exposed);
                    let sink = alignment.is_none()
                        && !self.unborrowed.contains(&variable.id)
                        && exposed.is_some();
                    let found = structure::ZeroedLet {
                        sink,
                        nested: sink && exposed == Some(false),
                        mutable: mutable && !facts.is_some_and(|facts| facts.assigned_once),
                    };
                    let entry = self.zeroed_lets.entry(name.clone()).or_insert(found);
                    *entry = structure::ZeroedLet {
                        sink: entry.sink && found.sink,
                        nested: entry.nested && found.nested,
                        mutable: entry.mutable || found.mutable,
                    };
                }
                Stmt::local(
                    if uninitialized {
                        rust::LocalOrigin::SourceUninitialized
                    } else {
                        rust::LocalOrigin::Source
                    },
                    name,
                    mutable,
                    Some(ty),
                    init,
                )
                .with_spelling(spelling)
            }
            ir::Statement::Expression(value) => match &value.node.value {
                ValueKind::Void | ValueKind::VaEnd { .. } => Stmt::Block(rust::Block::default()),
                ValueKind::Call { .. } if self.elided_release(value) => {
                    Stmt::Block(rust::Block::default())
                }
                ValueKind::Call {
                    callee, arguments, ..
                } if let Some((place, zero)) = self.zero_reset(callee, arguments)? => {
                    self.lower_assignment(place, zero)?
                }
                ValueKind::VaStart {
                    list,
                    convention: ir::VaConvention::Target,
                } => {
                    let target = self.lower_type(&list.ty)?;
                    self.lower_assignment(list, static_va_list(Expr::var(VA_ARGS.into()), target))?
                }
                ValueKind::VaCopy {
                    destination,
                    source,
                    convention,
                } => {
                    let unsafe_source = self.place_is_unsafe(source);
                    let source = self.lower_place(source)?;
                    let source = match convention {
                        ir::VaConvention::Target if unsafe_source => {
                            unsafe_op(clone_va_list(through_raw_pointer(source)))
                        }
                        ir::VaConvention::Target => clone_va_list(source),
                        ir::VaConvention::Win64 => source,
                    };
                    self.lower_assignment(destination, source)?
                }
                ValueKind::Update {
                    place,
                    computation,
                    ordering: None,
                    ..
                } => {
                    let value = self.lower_value(&updated_value(place, computation))?;
                    compound_assignment(self.lower_assignment(place, value)?)
                }
                _ => {
                    let outer = self.discarded_call.replace(value.node.id);
                    let lowered = self.lower_value(value);
                    self.discarded_call = outer;
                    Stmt::Expr(lowered?)
                }
            },
            ir::Statement::Write {
                place:
                    place @ ir::Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
                value,
                ordering: None,
                ..
            } if !place.access.volatile
                && let Some(reallocation) = self.lower_reallocation(*id, value)? =>
            {
                reallocation
            }
            ir::Statement::Write {
                place:
                    place @ ir::Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
                value,
                ordering: None,
                ..
            } if !place.access.volatile
                && let Some(borrow) = self.borrow_of(*id) =>
            {
                self.reassigned_borrows.insert(*id);
                Stmt::Assign {
                    target: Expr::var(self.binding_name(*id).as_str().into()),
                    value: self.lower_borrow(value, borrow)?,
                }
            }
            ir::Statement::Write {
                place,
                value,
                ordering,
                ..
            } => {
                let value = self.lower_value_into(place, value)?;
                match ordering {
                    Some(ordering) => {
                        Stmt::Expr(self.lower_atomic_access(place, ordering, Some(value))?)
                    }
                    None => self.lower_assignment(place, value)?,
                }
            }
            ir::Statement::Return(value) => {
                self.mark_macro_sites_returning();
                Stmt::Return(
                    value
                        .as_ref()
                        .map(|value| self.lower_returned(value))
                        .transpose()?,
                )
            }
            ir::Statement::Block(body) => Stmt::Scope {
                body: self.lower_statement_list(body)?,
            },
            ir::Statement::Defer(body) => self.defer_guard(body)?,
            ir::Statement::LabeledBlock { id, body } => {
                structure::labeled_block(self.break_label(*id), self.lower_statement_list(body)?)
            }
            ir::Statement::MacroExpansion { expansion, body } => {
                self.lower_macro_site(*expansion, body)?
            }
            ir::Statement::If {
                init,
                condition,
                then_body,
                else_body,
                folded: None,
            } if init.is_empty()
                && let Some(known) = self.owned_null_condition(condition) =>
            {
                self.lower_known_if(known, then_body, else_body.as_deref())?
            }
            ir::Statement::If {
                init,
                condition,
                then_body,
                else_body,
                folded: None,
            } if init.is_empty()
                && let Some(lowered) = self.lower_if_let(
                    condition,
                    then_body,
                    else_body.as_deref().unwrap_or_default(),
                )? =>
            {
                lowered
            }
            ir::Statement::If {
                init,
                condition,
                then_body,
                else_body,
                folded,
            } => {
                let mut block = self.lower_statement_list(init)?;
                let if_stmt = Stmt::If {
                    cond: self.lower_folded(condition, folded.is_some(), Self::lower_condition)?,
                    then_body: self.lower_statement_list(then_body)?,
                    else_body: else_body
                        .as_ref()
                        .map(|body| self.lower_statement_list(body))
                        .transpose()?
                        .unwrap_or_default(),
                };
                if block.is_empty() {
                    if_stmt
                } else {
                    block.push(if_stmt);
                    Stmt::Scope { body: block }
                }
            }
            ir::Statement::While {
                id,
                condition,
                body,
            } => {
                self.direct_continues.insert(*id);
                let body = self.lower_statement_list(body)?;
                if condition.statements.is_empty() {
                    let cond = self.lower_condition(&condition.value)?;
                    if matches!(cond, Expr::Value(rust::RustValue::Bool(true))) {
                        let mut body = body;
                        let label = self.loop_label(*id, &mut body);
                        return Ok(structure::loop_or_while(label, body));
                    }
                    let mut stmts = body;
                    let label = self.loop_label(*id, &mut stmts);
                    Stmt::While {
                        label,
                        cond,
                        body: rust::Block { stmts, tail: None },
                    }
                } else {
                    let (mut loop_body, condition) = self.lower_exit_condition(condition)?;
                    loop_body.push(Stmt::If {
                        cond: condition,
                        then_body: vec![Stmt::Break(None)],
                        else_body: Vec::new(),
                    });
                    loop_body.extend(body);
                    let label = self.loop_label(*id, &mut loop_body);
                    Stmt::Loop {
                        label,
                        body: loop_body,
                    }
                }
            }
            ir::Statement::For {
                id,
                init,
                condition,
                increment,
                body,
            } => {
                if let Some(counted) = self.tables.facts.counted_loop(*id)
                    && let Some(lowered) = self.lower_counted_for(*id, init, counted, body)?
                {
                    return Ok(lowered);
                }
                let mut statements = self.lower_statement_list(init)?;
                if increment.is_none() {
                    self.direct_continues.insert(*id);
                }
                let body = self.lower_statement_list(body)?;
                let mut loop_body = Vec::new();
                let head = match condition {
                    Some(condition) if condition.statements.is_empty() => {
                        Some(self.lower_condition(&condition.value)?).filter(|cond| {
                            !matches!(cond, Expr::Value(rust::RustValue::Bool(true)))
                        })
                    }
                    Some(condition) => {
                        let (prefix, exit) = self.lower_exit_condition(condition)?;
                        loop_body.extend(prefix);
                        loop_body.push(Stmt::If {
                            cond: exit,
                            then_body: vec![Stmt::Break(None)],
                            else_body: Vec::new(),
                        });
                        None
                    }
                    None => None,
                };
                match increment {
                    Some(increment) => {
                        self.push_continue_block(&mut loop_body, *id, body);
                        loop_body.extend(self.lower_evaluation_statements(increment)?);
                    }
                    None => loop_body.extend(body),
                }
                let label = self.loop_label(*id, &mut loop_body);
                let lowered = match head {
                    Some(cond) => Stmt::While {
                        label,
                        cond,
                        body: rust::Block {
                            stmts: loop_body,
                            tail: None,
                        },
                    },
                    None => structure::loop_or_while(label, loop_body),
                };
                if !structure::binds(&statements) {
                    self.pending.splice(0..0, statements);
                    return Ok(lowered);
                }
                statements.push(lowered);
                Stmt::Scope { body: statements }
            }
            ir::Statement::DoWhile {
                id,
                body,
                condition,
            } => {
                let body = self.lower_statement_list(body)?;
                let mut loop_body = Vec::new();
                self.push_continue_block(&mut loop_body, *id, body);
                let (prefix, condition) = self.lower_exit_condition(condition)?;
                loop_body.extend(prefix);
                loop_body.push(Stmt::If {
                    cond: condition,
                    then_body: vec![Stmt::Break(None)],
                    else_body: Vec::new(),
                });
                let label = self.loop_label(*id, &mut loop_body);
                structure::loop_or_while(label, loop_body)
            }
            ir::Statement::Switch {
                id,
                init,
                discriminant,
                body,
                folded,
            } => {
                let mut block = self.lower_statement_list(init)?;
                let switch_stmt = self
                    .lower_switch(*id, discriminant, folded.as_ref(), body)
                    .map_err(|error| error.within(Site::of(statement), "in switch".into()))?;
                if block.is_empty() {
                    switch_stmt
                } else {
                    block.push(switch_stmt);
                    Stmt::Scope { body: block }
                }
            }
            ir::Statement::Break(id) => Stmt::Break(Some(self.break_label(*id))),
            ir::Statement::Continue(id) if self.direct_continues.contains(id) => {
                Stmt::Continue(Some(self.break_label(*id)))
            }
            ir::Statement::Continue(id) => Stmt::Break(Some(self.continue_label(*id))),
            ir::Statement::Fence { ordering, scope } => {
                Stmt::Expr(self.lower_fence(*scope, ordering)?.ok_or_else(|| {
                    Failure::from(Construct::Statement {
                        kind: "Fence".into(),
                        ir: statement.display().to_string(),
                    })
                })?)
            }
            ir::Statement::Assert {
                condition,
                message,
                debug_only,
            } => {
                let condition = match condition {
                    Some(condition) => Some(self.lower_condition(condition)?),
                    None => debug_only.then(|| Expr::Value(false.into())),
                };
                let message = message
                    .as_ref()
                    .map(|message| Expr::Str(message.replace('{', "{{").replace('}', "}}")));
                Stmt::Expr(Expr::Macro {
                    name: match condition {
                        Some(_) if *debug_only => "debug_assert",
                        Some(_) => "assert",
                        None => "panic",
                    }
                    .into(),
                    args: condition.into_iter().chain(message).collect(),
                })
            }
            ir::Statement::Asm(asm) => self.lower_asm(statement, asm, 0, None)?,
            ir::Statement::OmpParallel(region) => self.lower_omp_parallel(statement, region)?,
            ir::Statement::Null => Stmt::Block(rust::Block::default()),
            _ => {
                return Err(Construct::Statement {
                    kind: variant_name(&statement.value),
                    ir: statement.display().to_string(),
                }
                .into());
            }
        })
    }

    pub(super) fn lower_statement_list(
        &mut self,
        statements: &[slate_parser::ast::Span<ir::Statement>],
    ) -> Result<Vec<Stmt>> {
        let outer = self.present.clone();
        let lowered = self.lower_regions(statements);
        self.present = outer;
        lowered
    }

    pub(super) fn lower_evaluation_list(
        &mut self,
        evaluation: &ir::Evaluation,
    ) -> Result<Vec<Stmt>> {
        let mut mentions = super::switch::Mentions::default();
        ir::walk_value_ref(&evaluation.value, &mut mentions);
        let outer = std::mem::replace(&mut self.tail_mentions, mentions.0);
        let lowered = self.lower_statement_list(&evaluation.statements);
        self.tail_mentions = outer;
        lowered
    }

    fn lower_regions(
        &mut self,
        statements: &[slate_parser::ast::Span<ir::Statement>],
    ) -> Result<Vec<Stmt>> {
        let Some(region) = control_flow::residual(statements) else {
            return self.lower_structured_list(statements);
        };
        let mut lowered = self.lower_structured_list(&statements[..region.start])?;
        lowered
            .extend(self.lower_dispatch(&statements[region.clone()], &statements[region.end..])?);
        lowered.extend(self.lower_structured_list(&statements[region.end..])?);
        Ok(lowered)
    }

    fn lower_structured_list(
        &mut self,
        statements: &[slate_parser::ast::Span<ir::Statement>],
    ) -> Result<Vec<Stmt>> {
        let mut lowered = Vec::with_capacity(statements.len());
        let mut statements = statements.iter().peekable();
        while let Some(statement) = statements.next() {
            if let Some(folded) = self.lower_branch_init(statement, &mut statements)? {
                lowered.extend(folded);
                continue;
            }
            if let ir::Statement::If {
                init,
                condition,
                then_body,
                else_body: None,
                folded: None,
            } = &statement.value
                && init.is_empty()
                && let Some(guard) = self.lower_let_else(condition, then_body)?
            {
                lowered.push(guard);
                continue;
            }
            printf::extend_flushed(&mut lowered, self.lower_statement(statement)?);
            if let ir::Statement::Let(variable) = &statement.value
                && let Some(cleanup) = variable.cleanup
            {
                lowered.extend(self.cleanup_guard(variable, cleanup)?);
            }
        }
        Ok(lowered)
    }

    pub(super) fn zero_value(&mut self, ty: &ir::Type) -> Result<Expr> {
        Ok(match ty {
            ir::Type::Array {
                element,
                length: Some(length),
            } => match self.lower_type(element)? {
                rust::Type::Prim(Prim::Bool) => Expr::ArrayRepeat {
                    elem: Box::new(Expr::Value(rust::RustValue::Bool(false))),
                    len: *length as usize,
                },
                ty @ (rust::Type::Prim(_) | rust::Type::Ptr { .. }) => Expr::ArrayRepeat {
                    elem: Box::new(Expr::cast(Expr::Value(rust::RustValue::I64(0)), ty)),
                    len: *length as usize,
                },
                _ => {
                    let lowered = self.lower_type(ty)?;
                    self.record_zero(ty, &lowered).unwrap_or_else(zeroed)
                }
            },
            ir::Type::Sizeless(name) if let Some(zero) = sve::sve_zero(name) => zero,
            #[expect(
                slate::sensitive_wildcard,
                reason = "fixed arrays and SVE types have their own zero; every other type zeroes by its lowered Rust type"
            )]
            ty => match self.lower_type(ty)? {
                rust::Type::Prim(Prim::Bool) => Expr::Value(rust::RustValue::Bool(false)),
                ty @ rust::Type::Prim(_) => Expr::cast(Expr::Value(rust::RustValue::I64(0)), ty),
                lowered => self.zero_of(ty, &lowered).unwrap_or_else(zeroed),
            },
        })
    }

    fn zero_reset<'v>(
        &mut self,
        callee: &ir::Callee,
        arguments: &'v [ir::Value],
    ) -> Result<Option<(&'v ir::Place, Expr)>> {
        let [destination, byte, length] = arguments else {
            return Ok(None);
        };
        if self.known_callee(callee) != Some(crate::function_identity::Known::MemSet)
            || arguments
                .iter()
                .any(|argument| self.tables.macro_values.contains_key(&argument.node.id))
            || slate_analysis::nonnegative_integer_constant(byte) != Some(0)
        {
            return Ok(None);
        }
        let mut pointer = destination;
        while let ValueKind::Copy { operand, .. }
        | ValueKind::Convert {
            kind: ir::ConversionKind::PointerCast,
            operand,
            ..
        } = &pointer.node.value
        {
            pointer = operand;
        }
        let ValueKind::AddressOf(
            place @ ir::Place {
                kind: ir::PlaceKind::Binding(binding),
                ..
            },
        ) = &pointer.node.value
        else {
            return Ok(None);
        };
        if !self
            .tables
            .facts
            .binding(*binding)
            .is_some_and(|facts| facts.padding_unobserved)
            || self.tables.storage_of(&place.ty).map(|(size, _)| size)
                != slate_analysis::nonnegative_integer_constant(length)
        {
            return Ok(None);
        }
        let lowered = self.lower_type(&place.ty)?;
        Ok(self
            .record_zero(&place.ty, &lowered)
            .map(|zero| (place, zero)))
    }

    pub(super) fn lower_initializer(
        &mut self,
        object: BindingId,
        value: &ir::Value,
    ) -> Result<Expr> {
        self.padding_unobserved = matches!(value.node.value, ValueKind::Aggregate { .. })
            && self
                .tables
                .facts
                .binding(object)
                .is_some_and(|facts| facts.padding_unobserved);
        let lowered = self.lower_value_as(value, self.tables.representation(object));
        self.padding_unobserved = false;
        lowered
    }

    fn lower_value_into(&mut self, place: &ir::Place, value: &ir::Value) -> Result<Expr> {
        match place.kind {
            PlaceKind::Binding(binding) => {
                self.lower_value_as(value, self.tables.representation(binding))
            }
            _ if let Some((_, _, element)) = self.arch_tuple_element(place) => {
                self.lower_value_as(value, Some(element))
            }
            _ => self.lower_value(value),
        }
    }

    pub(super) fn zero_of(&mut self, ty: &ir::Type, lowered: &rust::Type) -> Option<Expr> {
        let mut records = Vec::new();
        let zero = self.zero_constant(ty, lowered, &mut records)?;
        self.dependencies.zero_used.extend(records);
        Some(zero)
    }

    fn record_zero(&mut self, ty: &ir::Type, lowered: &rust::Type) -> Option<Expr> {
        let mut records = Vec::new();
        let zero = self.zero_constant(ty, lowered, &mut records)?;
        if records.is_empty() {
            return None;
        }
        self.dependencies.zero_used.extend(records);
        Some(zero)
    }

    pub(super) fn lower_branch_init<'s>(
        &mut self,
        statement: &'s slate_parser::ast::Span<ir::Statement>,
        rest: &mut std::iter::Peekable<
            impl Iterator<Item = &'s slate_parser::ast::Span<ir::Statement>>,
        >,
    ) -> Result<Option<Vec<Stmt>>> {
        let Some(mutable) = self.branch_initialized(&statement.value) else {
            return Ok(None);
        };
        let Some(branches) = rest.next_if(|next| {
            matches!(
                next.value,
                ir::Statement::If {
                    else_body: Some(_),
                    ..
                }
            )
        }) else {
            return Ok(None);
        };
        let declaration = self.lower_statement(statement)?;
        let mut branches = self.lower_statement(branches)?;
        if let [
            Stmt::If {
                then_body,
                else_body,
                ..
            },
        ] = branches.as_mut_slice()
        {
            structure::flatten_scopes(then_body, &self.tables.shadowed);
            structure::flatten_scopes(else_body, &self.tables.shadowed);
        }
        Ok(Some(fold_branch_init(declaration, branches, mutable)))
    }

    fn branch_initialized(&self, statement: &ir::Statement) -> Option<bool> {
        let (ir::Statement::Temporary { id, .. } | ir::Statement::Let(ir::Variable { id, .. })) =
            statement
        else {
            return None;
        };
        let mutability = self.tables.facts.binding(*id)?.branch_init.as_ref()?;
        Some(self.requires_mut(Some(mutability)))
    }

    fn range_index(&self, binding: BindingId) -> bool {
        self.tables.facts.range_index(binding) && !self.switch_lets.contains(&binding)
    }

    fn lower_counted_for(
        &mut self,
        id: BindingId,
        init: &[slate_parser::ast::Span<ir::Statement>],
        counted: &slate_analysis::CountedLoop,
        body: &[slate_parser::ast::Span<ir::Statement>],
    ) -> Result<Option<Stmt>> {
        let Some((last, prefix)) = init.split_last() else {
            return Ok(None);
        };
        let name = self.binding_name(counted.index);
        match &last.value {
            ir::Statement::Let(index) => {
                if index.id != counted.index
                    || self
                        .tables
                        .over_alignment(&index.ty, index.alignment)
                        .is_some()
                {
                    return Ok(None);
                }
            }
            ir::Statement::Write { .. } if self.range_index(counted.index) => {}
            _ => return Ok(None),
        }
        let (mut start, mut end) = (counted.start.clone(), counted.end.clone());
        if self.macro_template_check {
            ir::strip_all_macro_structure_in_value(&mut start);
            ir::strip_all_macro_structure_in_value(&mut end);
        }
        let outer = self.declaring.replace(Some((counted.index, false)));
        let start = self.lower_value(&start);
        if matches!(self.declaring.replace(outer), Some((_, true))) {
            return Ok(None);
        }
        let start = start?;
        let mut end = self.lower_value(&end)?;
        if counted.inclusive {
            end = Expr::Binary {
                op: rust::BinOp::Add,
                lhs: Box::new(end),
                rhs: Box::new(Expr::Value(rust::RustValue::I64(1))),
            };
        }
        let mut statements = self.lower_statement_list(prefix)?;
        self.direct_continues.insert(id);
        let elements = counted
            .elements
            .and_then(|elements| Some((elements.index, self.element_array(elements.array)?)));
        let element_index = elements.as_ref().map(|(index, _)| *index);
        let iter = match elements {
            Some((index, array)) => {
                self.element_reads.insert(index, name.clone());
                Expr::MethodCall {
                    recv: Box::new(Expr::MethodCall {
                        recv: Box::new(array),
                        method: "iter".into(),
                        args: Vec::new(),
                        unsafe_: rust::Unsafe(false),
                    }),
                    method: "copied".into(),
                    args: Vec::new(),
                    unsafe_: rust::Unsafe(false),
                }
            }
            None => Expr::Range {
                start: Box::new(start),
                end: Box::new(end),
            },
        };
        let mut body = self.lower_statement_list(body)?;
        if let Some(index) = element_index
            && self.element_reads.remove(&index).is_some()
        {
            return Err(Invariant::UnloweredElementRead(index).into());
        }
        statements.push(Stmt::For {
            label: self.loop_label(id, &mut body),
            pat: name,
            iter,
            body,
        });
        Ok(Some(Stmt::Scope { body: statements }))
    }

    fn element_array(&self, array: BindingId) -> Option<Expr> {
        let expr = self.lower_binding(array);
        let plain = |expr: &Expr| {
            matches!(
                expr,
                Expr::Var {
                    unsafe_: rust::Unsafe(false),
                    ..
                }
            )
        };
        match &expr {
            Expr::TupleField { base, index: 0 } if plain(base) => Some(expr),
            expr if plain(expr) => Some(expr.clone()),
            _ => None,
        }
    }

    pub(super) fn cleanup_call(&mut self, cleanup: BindingId, pointer: Expr) -> Result<Expr> {
        let handler = self
            .tables
            .names
            .get(&cleanup)
            .ok_or(Invariant::UnknownCallee(cleanup))?;
        let call = Expr::Call {
            func: Box::new(Expr::var(handler.rust.as_str().into())),
            args: vec![Expr::cast(pointer, rust::Type::Custom("*mut _".into()))],
            binding: CallBinding::Direct {
                identity: handler.identity,
                canonical_type: None,
                trusted_declaration: None,
                trusted_headers: Default::default(),
            },
            unsafe_: rust::Unsafe(false),
        };
        Ok(if handler.is_unsafe {
            unsafe_op(call)
        } else {
            call
        })
    }

    fn defer_guard(&mut self, body: &[slate_parser::ast::Span<ir::Statement>]) -> Result<Stmt> {
        let name = format!("__slate_defer_{}", self.next_temp());
        let stmts = self.lower_statement_list(body)?;
        Ok(Stmt::local(
            rust::LocalOrigin::Synthetic,
            name,
            false,
            None,
            Some(Expr::Call {
                func: Box::new(Expr::var("::slate_support::Guard".into())),
                args: vec![Expr::Ref {
                    mutable: true,
                    expr: Box::new(Expr::Closure {
                        params: Vec::new(),
                        body: Box::new(Expr::Block(Box::new(rust::Block { stmts, tail: None }))),
                    }),
                }],
                binding: CallBinding::Generated,
                unsafe_: rust::Unsafe(false),
            }),
        ))
    }

    fn cleanup_guard(&mut self, variable: &ir::Variable, cleanup: BindingId) -> Result<[Stmt; 2]> {
        let target = self.binding_name(variable.id);
        let pointer = format!("__slate_cleanup_ptr_{}", self.local_index(variable.id));
        let call = self.cleanup_call(cleanup, Expr::var(pointer.as_str().into()))?;
        Ok([
            Stmt::local(
                rust::LocalOrigin::Synthetic,
                pointer,
                false,
                None,
                Some(Expr::cast(
                    Expr::AddrOf {
                        mutable: true,
                        expr: Box::new(Expr::var(target.as_str().into())),
                    },
                    rust::Type::Custom("*mut _".into()),
                )),
            ),
            Stmt::local(
                rust::LocalOrigin::Synthetic,
                format!("__slate_cleanup_{}", self.local_index(variable.id)),
                false,
                None,
                Some(Expr::Call {
                    func: Box::new(Expr::var("::slate_support::Guard".into())),
                    args: vec![Expr::Ref {
                        mutable: true,
                        expr: Box::new(Expr::Closure {
                            params: Vec::new(),
                            body: Box::new(call),
                        }),
                    }],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                }),
            ),
        ])
    }

    pub(super) fn lower_statement(
        &mut self,
        statement: &slate_parser::ast::Span<ir::Statement>,
    ) -> Result<Vec<Stmt>> {
        if let ir::Statement::NestedFunction(nested) = &statement.value {
            self.lower_nested_function(statement, nested)
                .map_err(|error| error.used_at(Site::of(statement)))?;
            return Ok(Vec::new());
        }
        if let Some(printed) = self.lower_print(statement)? {
            return Ok(printed);
        }
        let sunk = match &statement.value {
            ir::Statement::Write {
                place:
                    ir::Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
                ..
            } => self.sunk_lets.remove(id),
            #[expect(
                slate::sensitive_wildcard,
                reason = "only the single write of a sunk local declares it"
            )]
            _ => None,
        };
        let outer = std::mem::take(&mut self.pending);
        let lowered = self.lower_statement_node(statement);
        let mut before = std::mem::replace(&mut self.pending, outer);
        let mut lowered = lowered.map_err(|error| error.used_at(Site::of(statement)))?;
        if let Some((name, ty, _)) = sunk {
            lowered = match lowered {
                Stmt::Assign {
                    target: Expr::Var { name: target, .. },
                    value,
                } if target.as_str() == name => Stmt::local(
                    rust::LocalOrigin::Source,
                    name,
                    false,
                    Some(ty),
                    Some(value),
                ),
                lowered => {
                    before.insert(
                        0,
                        Stmt::local(
                            rust::LocalOrigin::SourceUninitialized,
                            name,
                            true,
                            Some(ty),
                            None,
                        ),
                    );
                    lowered
                }
            };
        }
        let diverges = matches!(
            &statement.value,
            ir::Statement::Expression(ir::Value {
                node: Span {
                    value: ValueKind::Call {
                        callee: ir::Callee::Direct(id),
                        ..
                    },
                    ..
                },
                ..
            }) if self.tables.needs_noreturn_unreachable(*id)
        ) && !matches!(&lowered, Stmt::Expr(expr) if structure::is_exit_path(expr));
        let writes_stdout = self.writes_stdout(&statement.value);
        Ok(before
            .into_iter()
            .chain(writes_stdout.then(printf::stdout_flush_stmt))
            .chain((!is_placeholder(&lowered)).then_some(lowered))
            .chain(writes_stdout.then(printf::c_stdout_flush_stmt))
            .chain(self.after_declaration.take())
            .chain(diverges.then(|| Stmt::Expr(noreturn_unreachable())))
            .collect())
    }
}

fn is_placeholder(statement: &Stmt) -> bool {
    match statement {
        Stmt::Block(block) => block.stmts.is_empty() && block.tail.is_none(),
        Stmt::Expr(Expr::Block(block)) => block.stmts.is_empty() && block.tail.is_none(),
        _ => false,
    }
}

fn initialized_let(
    initializer: &ir::Value,
    name: String,
    mutable: bool,
    ty: rust::Type,
    init: Expr,
) -> Stmt {
    let branches = matches!(
        &initializer.node.value,
        ValueKind::Conditional { then_value, else_value, .. }
            if matches!(then_value.node.value, ValueKind::StatementExpression(_))
                && matches!(else_value.node.value, ValueKind::StatementExpression(_))
    );
    match init {
        Expr::If {
            cond,
            then_expr,
            else_expr,
        } if branches => {
            let (then_body, then_value) = initializer_arm(*then_expr);
            let (else_body, else_value) = initializer_arm(*else_expr);
            Stmt::LetIf {
                name,
                mutable,
                ty: Some(ty),
                cond: *cond,
                then_body,
                then_value,
                else_body,
                else_value,
            }
        }
        init => Stmt::local(
            rust::LocalOrigin::Source,
            name,
            mutable,
            Some(ty),
            Some(init),
        ),
    }
}

fn fold_branch_init(declaration: Vec<Stmt>, branches: Vec<Stmt>, mutable: bool) -> Vec<Stmt> {
    let (
        [Stmt::Let { name, ty, .. }],
        [
            Stmt::If {
                cond,
                then_body,
                else_body,
            },
        ],
    ) = (declaration.as_slice(), branches.as_slice())
    else {
        return declaration.into_iter().chain(branches).collect();
    };
    let closing = |body: &[Stmt]| match body.split_last() {
        Some((
            Stmt::Assign {
                target: Expr::Var { name: target, .. },
                value,
            },
            earlier,
        )) if target.as_str() == name => Some((earlier.to_vec(), value.clone())),
        _ => None,
    };
    let (Some((then_body, then_value)), Some((else_body, else_value))) =
        (closing(then_body), closing(else_body))
    else {
        return declaration.into_iter().chain(branches).collect();
    };
    vec![Stmt::LetIf {
        name: name.clone(),
        mutable,
        ty: ty.clone(),
        cond: cond.clone(),
        then_body,
        then_value,
        else_body,
        else_value,
    }]
}

fn initializer_arm(expr: Expr) -> (Vec<Stmt>, Expr) {
    if let Expr::Block(mut block) = expr {
        if let Some(tail) = block.tail.take() {
            return (block.stmts, *tail);
        }
        (Vec::new(), Expr::Block(block))
    } else {
        (Vec::new(), expr)
    }
}

fn only_reads(value: &Expr) -> bool {
    match value {
        Expr::Value(_) | Expr::Var { .. } => true,
        Expr::Cast { expr, .. }
        | Expr::Unary { expr, .. }
        | Expr::AddrOf {
            mutable: false,
            expr,
        }
        | Expr::Field { base: expr, .. } => only_reads(expr),
        Expr::Binary { lhs, rhs, .. } => only_reads(lhs) && only_reads(rhs),
        Expr::MethodCall {
            recv, method, args, ..
        } => method.starts_with(places::BIT_FIELD_GETTER) && args.is_empty() && only_reads(recv),
        #[expect(
            slate::sensitive_wildcard,
            reason = "anything else may write or borrow the storage the setter borrows"
        )]
        _ => false,
    }
}

struct ReadOld<'a> {
    place: &'a ir::Place,
    nested: u32,
}

impl ir::Visitor for ReadOld<'_> {
    fn value_kind(&mut self, kind: &ValueKind) {
        self.nested += u32::from(matches!(kind, ValueKind::Update { .. }));
    }

    fn rewrite_value(&mut self, value: &mut ir::Value) {
        self.nested -= u32::from(matches!(value.node.value, ValueKind::Update { .. }));
        if self.nested == 0 && matches!(value.node.value, ValueKind::OldValue) {
            value.node.value = ValueKind::Read {
                place: self.place.clone(),
                ordering: None,
            };
        }
    }
}

fn updated_value(place: &ir::Place, computation: &ir::Value) -> ir::Value {
    let mut value = computation.clone();
    ir::walk_function_value(&mut value, &mut ReadOld { place, nested: 0 });
    value
}

pub(super) fn fold_compound_assignments(stmts: &mut [Stmt]) {
    for stmt in stmts {
        match stmt {
            Stmt::Scope { body } => fold_compound_assignments(body),
            Stmt::Block(body) => fold_compound_assignments(&mut body.stmts),
            _ => {
                let assignment = std::mem::replace(stmt, Stmt::Break(None));
                *stmt = compound_assignment(assignment);
            }
        }
    }
}

fn compound_assignment(assignment: Stmt) -> Stmt {
    match assignment {
        Stmt::Assign {
            target,
            value:
                Expr::Binary {
                    op:
                        op @ (rust::BinOp::Add
                        | rust::BinOp::Sub
                        | rust::BinOp::Mul
                        | rust::BinOp::Div
                        | rust::BinOp::Rem
                        | rust::BinOp::BitAnd
                        | rust::BinOp::BitOr
                        | rust::BinOp::BitXor
                        | rust::BinOp::Shl
                        | rust::BinOp::Shr),
                    lhs,
                    rhs,
                },
        } if *lhs == target => Stmt::CompoundAssign {
            target,
            op,
            value: *rhs,
        },
        other => other,
    }
}
