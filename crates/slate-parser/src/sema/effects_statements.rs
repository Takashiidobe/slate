use super::effects::Hoister;
use super::evaluation_order::EvaluationOrder;
use super::numeric::ResolveError;
use crate::ast::Span;
use crate::ir::*;
use foldhash::HashMap;

pub(super) fn normalize(
    module: &mut Module,
    next_id: u32,
    access: HashMap<BindingId, Access>,
    order: EvaluationOrder,
) -> Result<(), ResolveError> {
    let effect_free = module
        .functions
        .iter()
        .filter(|function| function.semantics.memory.is_some())
        .map(|function| function.value.id)
        .collect();
    let mut hoister = Hoister::new(next_id, module.target.pointer_width, access, effect_free);
    hoister.shared = super::footprint::shared_bindings(module);
    hoister.evaluation_order = order;
    hoister.source_ordered_builtins = module
        .functions
        .iter()
        .filter(|function| function.value.name.starts_with("__builtin_stdc_"))
        .map(|function| function.value.id)
        .collect();
    hoister.macro_roots = module
        .macro_values
        .iter()
        .map(|(id, wraps)| (*id, wraps.iter().map(|wrap| wrap.expansion()).collect()))
        .collect();
    hoister.c_nodes = std::mem::take(&mut module.c_types.nodes);
    hoister.c_bindings = std::mem::take(&mut module.c_types.bindings);
    for function in &mut module.functions {
        if let Some(body) = &mut function.value.body {
            *body = hoister.statements(std::mem::take(body))?;
        }
    }
    module.c_types.nodes = hoister.c_nodes;
    module.c_types.bindings = hoister.c_bindings;
    module.next_binding = hoister.next_id;
    module.macro_hoisted_runs = hoister.hoisted_runs;
    for expansion in hoister.split_expansions {
        module
            .macro_rejections
            .entry(expansion)
            .or_insert("hoist_split_region");
    }
    Ok(())
}

impl Hoister {
    fn evaluation(
        &mut self,
        evaluation: Evaluation,
        discarded: bool,
    ) -> Result<Evaluation, ResolveError> {
        let mut statements = self.statements(evaluation.statements)?;
        let value = if discarded {
            let node = evaluation.value.node.clone();
            self.discard(evaluation.value, None, &mut statements)?;
            Value {
                ty: Type::Void,
                node: node.derive(ValueKind::Void),
            }
        } else {
            self.value(evaluation.value, &mut statements)?
        };
        Ok(Evaluation { statements, value })
    }

    pub(super) fn statements(
        &mut self,
        body: Vec<Span<Statement>>,
    ) -> Result<Vec<Span<Statement>>, ResolveError> {
        let mut out = Vec::new();
        for statement in body {
            let span = statement.clone().with_value(());
            let statement = match statement.value {
                Statement::Comment(text) => Statement::Comment(text),
                Statement::NestedFunction(mut nested) => {
                    if let Some(body) = nested.function.body.take() {
                        nested.function.body = Some(self.statements(body)?);
                    }
                    Statement::NestedFunction(nested)
                }
                Statement::MacroExpansion { expansion, body } => Statement::MacroExpansion {
                    expansion,
                    body: self.statements(body)?,
                },
                Statement::Defer(body) => Statement::Defer(self.statements(body)?),
                Statement::Expression(value) => {
                    self.discard(value, Some(span.clone()), &mut out)?;
                    continue;
                }
                Statement::Let(mut variable) => {
                    if let Some(initializer) = variable.initializer.take() {
                        let mut effects = Vec::new();
                        let value = self.value(initializer, &mut effects)?;
                        if effects.is_empty() {
                            variable.initializer = Some(value);
                        } else {
                            let place = Place::new(
                                variable.ty.clone(),
                                PlaceKind::Binding(variable.id),
                                self.access.get(&variable.id).copied().unwrap_or_default(),
                            );
                            out.push(span.clone().with_value(Statement::Let(variable)));
                            out.extend(effects);
                            let ordering = place.implicit_ordering();
                            out.push(span.derive(Statement::Write {
                                place,
                                value,
                                ordering,
                                unsequenced: false,
                            }));
                            continue;
                        }
                    }
                    Statement::Let(variable)
                }
                Statement::Temporary {
                    id,
                    ty,
                    initializer,
                    unsequenced,
                } => Statement::Temporary {
                    id,
                    ty,
                    initializer: initializer.map(|v| self.value(v, &mut out)).transpose()?,
                    unsequenced,
                },
                Statement::Write {
                    place,
                    value,
                    ordering,
                    unsequenced: _,
                } => {
                    let store = Value {
                        ty: place.ty.clone(),
                        node: span.with_value(ValueKind::Store {
                            place,
                            value: Box::new(value),
                            ordering,
                        }),
                    };
                    self.discard(store, None, &mut out)?;
                    continue;
                }
                Statement::Assert {
                    condition,
                    message,
                    debug_only,
                } => {
                    let condition = condition.map(Box::new);
                    self.assert(&span, condition, message, debug_only, &mut out)?;
                    continue;
                }
                Statement::Return(value) => {
                    Statement::Return(value.map(|v| self.value(v, &mut out)).transpose()?)
                }
                Statement::ComputedGoto(value) => {
                    Statement::ComputedGoto(self.value(value, &mut out)?)
                }
                Statement::Block(body) => Statement::Block(self.statements(body)?),
                Statement::LabeledBlock { id, body } => Statement::LabeledBlock {
                    id,
                    body: self.statements(body)?,
                },
                Statement::If {
                    init,
                    condition,
                    then_body,
                    else_body,
                    folded,
                } => {
                    let mut init = self.statements(init)?;
                    let condition = if init.is_empty() {
                        self.value(condition, &mut out)?
                    } else {
                        self.value(condition, &mut init)?
                    };
                    Statement::If {
                        init,
                        condition,
                        then_body: self.statements(then_body)?,
                        else_body: else_body.map(|b| self.statements(b)).transpose()?,
                        folded,
                    }
                }
                Statement::While {
                    id,
                    condition,
                    body,
                } => Statement::While {
                    id,
                    condition: self.evaluation(condition, false)?,
                    body: self.statements(body)?,
                },
                Statement::DoWhile {
                    id,
                    body,
                    condition,
                } => Statement::DoWhile {
                    id,
                    body: self.statements(body)?,
                    condition: self.evaluation(condition, false)?,
                },
                Statement::For {
                    id,
                    init,
                    condition,
                    increment,
                    body,
                } => Statement::For {
                    id,
                    init: self.statements(init)?,
                    condition: condition.map(|v| self.evaluation(v, false)).transpose()?,
                    increment: increment.map(|v| self.evaluation(v, true)).transpose()?,
                    body: self.statements(body)?,
                },
                Statement::Switch {
                    id,
                    init,
                    discriminant,
                    body,
                    folded,
                } => {
                    let mut init = self.statements(init)?;
                    let discriminant = if init.is_empty() {
                        self.value(discriminant, &mut out)?
                    } else {
                        self.value(discriminant, &mut init)?
                    };
                    Statement::Switch {
                        id,
                        init,
                        discriminant,
                        body: self.statements(body)?,
                        folded,
                    }
                }
                Statement::Case {
                    switch,
                    start,
                    end,
                    body,
                } => Statement::Case {
                    switch,
                    start,
                    end,
                    body: self.statements(body)?,
                },
                Statement::Default { switch, body } => Statement::Default {
                    switch,
                    body: self.statements(body)?,
                },
                Statement::OmpParallel(mut region) => {
                    region.condition = region
                        .condition
                        .map(|value| self.value(value, &mut out))
                        .transpose()?;
                    region.num_threads = region
                        .num_threads
                        .map(|value| self.value(value, &mut out))
                        .transpose()?;
                    region.body = self.statements(std::mem::take(&mut region.body))?;
                    Statement::OmpParallel(region)
                }
                Statement::OmpFor(mut region) => {
                    if let Some(schedule) = &mut region.schedule {
                        schedule.chunk = schedule
                            .chunk
                            .take()
                            .map(|value| self.value(value, &mut out))
                            .transpose()?;
                    }
                    let mut loops = Vec::new();
                    for nested in std::mem::take(&mut region.loops) {
                        loops.push(OmpLoop {
                            lower: self.value(nested.lower, &mut out)?,
                            upper: self.value(nested.upper, &mut out)?,
                            step: self.value(nested.step, &mut out)?,
                            ..nested
                        });
                    }
                    region.loops = loops;
                    region.body = self.statements(std::mem::take(&mut region.body))?;
                    Statement::OmpFor(region)
                }
                Statement::SehTry { id, body, handler } => Statement::SehTry {
                    id,
                    body: self.statements(body)?,
                    handler: match handler {
                        SehHandler::Except { filter, body } => SehHandler::Except {
                            filter: self.evaluation(filter, false)?,
                            body: self.statements(body)?,
                        },
                        SehHandler::Finally(body) => SehHandler::Finally(self.statements(body)?),
                    },
                },
                Statement::Asm(mut asm) => {
                    let mut placed = Vec::with_capacity(asm.operands.len());
                    for operand in std::mem::take(&mut asm.operands) {
                        let kind = match operand.kind {
                            AsmOperandKind::Out {
                                place,
                                early_clobber,
                            } => AsmOperandKind::Out {
                                place: self.place(place, &mut out)?,
                                early_clobber,
                            },
                            AsmOperandKind::InOut {
                                place,
                                input,
                                early_clobber,
                            } => AsmOperandKind::InOut {
                                place: self.place(place, &mut out)?,
                                input,
                                early_clobber,
                            },
                            kind @ (AsmOperandKind::In(_)
                            | AsmOperandKind::InPlace(_)
                            | AsmOperandKind::Symbol(_)
                            | AsmOperandKind::Memory { .. }) => kind,
                        };
                        placed.push(AsmOperand { kind, ..operand });
                    }
                    asm.operands = placed;
                    let order = asm.inputs_in_source_order();
                    let mut operands = std::mem::take(&mut asm.operands)
                        .into_iter()
                        .map(Some)
                        .collect::<Vec<_>>();
                    for index in order {
                        let Some(slot) = operands.get_mut(index) else {
                            continue;
                        };
                        let Some(operand) = slot.take() else {
                            continue;
                        };
                        let kind = match operand.kind {
                            AsmOperandKind::In(value) => {
                                AsmOperandKind::In(self.value(value, &mut out)?)
                            }
                            AsmOperandKind::InPlace(place) => {
                                AsmOperandKind::InPlace(self.place(place, &mut out)?)
                            }
                            AsmOperandKind::InOut {
                                place,
                                input: Some(input),
                                early_clobber,
                            } => AsmOperandKind::InOut {
                                place,
                                input: Some(AsmTiedInput {
                                    value: self.value(input.value, &mut out)?,
                                    operand: input.operand,
                                }),
                                early_clobber,
                            },
                            kind => kind,
                        };
                        *slot = Some(AsmOperand { kind, ..operand });
                    }
                    asm.operands = operands.into_iter().flatten().collect();
                    Statement::Asm(asm)
                }
                Statement::Label { id, name, body } => Statement::Label {
                    id,
                    name,
                    body: self.statements(body)?,
                },
                other @ (Statement::Null
                | Statement::Fence { .. }
                | Statement::Break(_)
                | Statement::Continue(_)
                | Statement::SehLeave(_)
                | Statement::Goto(_)) => other,
            };
            out.push(span.with_value(statement));
        }
        Ok(out)
    }
}
