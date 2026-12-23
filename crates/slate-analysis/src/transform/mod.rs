mod block_flatten;
mod const_fold;
mod dead_temporaries;
mod debug_asserts;
mod decl_init;
mod do_while_zero;
mod inline_temporaries;
mod labeled_blocks;
mod storage_order;
mod structure_goto;
mod temp_copies;
mod truth_canonicalize;
mod truth_locals;
mod unused_extents;

use crate::def_use::captured;
use foldhash::{HashMap, HashSet, HashSetExt};
use slate_ir::*;
use slate_parser::ast::{NodeId, Span};
pub use truth_canonicalize::negation;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Slot {
    BeforeMacroKeep,
    AfterMacroStrip,
}

pub struct Pass {
    pub name: &'static str,
    pub slots: &'static [Slot],
    decls: Option<fn(&mut Module)>,
    function: Option<fn(&mut Function, &mut PassContext)>,
}

pub(crate) struct PassContext<'a> {
    pub module: &'a mut Module,
    pub captured: &'a HashSet<BindingId>,
    pub visible: &'a HashMap<BindingId, String>,
}

pub static PASSES: &[Pass] = &[
    Pass {
        name: "debug-asserts",
        slots: &[Slot::BeforeMacroKeep],
        decls: Some(debug_asserts::transform),
        function: None,
    },
    Pass {
        name: "storage-order",
        slots: &[Slot::BeforeMacroKeep],
        decls: Some(storage_order::transform),
        function: None,
    },
    Pass {
        name: "structure-goto",
        slots: &[Slot::AfterMacroStrip],
        decls: None,
        function: Some(structure_goto::transform),
    },
    Pass {
        name: "truth-canonicalize",
        slots: &[Slot::AfterMacroStrip],
        decls: Some(truth_canonicalize::globals),
        function: Some(truth_canonicalize::transform),
    },
    Pass {
        name: "unused-extents",
        slots: &[Slot::AfterMacroStrip],
        decls: None,
        function: Some(unused_extents::transform),
    },
    Pass {
        name: "inline-temps",
        slots: &[Slot::BeforeMacroKeep, Slot::AfterMacroStrip],
        decls: None,
        function: Some(inline_temporaries::transform),
    },
    Pass {
        name: "temp-copies",
        slots: &[Slot::AfterMacroStrip],
        decls: None,
        function: Some(temp_copies::transform),
    },
    Pass {
        name: "const-fold",
        slots: &[Slot::AfterMacroStrip],
        decls: Some(const_fold::globals),
        function: Some(const_fold::transform),
    },
    Pass {
        name: "do-while-zero",
        slots: &[Slot::BeforeMacroKeep, Slot::AfterMacroStrip],
        decls: None,
        function: Some(do_while_zero::transform),
    },
    Pass {
        name: "block-flatten",
        slots: &[Slot::BeforeMacroKeep, Slot::AfterMacroStrip],
        decls: None,
        function: Some(block_flatten::transform),
    },
    Pass {
        name: "labeled-blocks",
        slots: &[Slot::BeforeMacroKeep, Slot::AfterMacroStrip],
        decls: None,
        function: Some(labeled_blocks::transform),
    },
    Pass {
        name: "dead-temporaries",
        slots: &[Slot::AfterMacroStrip],
        decls: None,
        function: Some(dead_temporaries::transform),
    },
    Pass {
        name: "decl-init",
        slots: &[Slot::AfterMacroStrip],
        decls: None,
        function: Some(decl_init::transform),
    },
    Pass {
        name: "truth-locals",
        slots: &[Slot::AfterMacroStrip],
        decls: None,
        function: Some(truth_locals::transform),
    },
];

fn run_functions(module: &mut Module, run: fn(&mut Function, &mut PassContext)) {
    let mut captured: HashSet<BindingId> = module
        .types
        .iter()
        .flat_map(|definition| match &definition.value.kind {
            TypeDefinitionKind::Record {
                fields: Some(fields),
                ..
            } => fields
                .iter()
                .flat_map(|field| captured(&field.ty))
                .collect(),
            TypeDefinitionKind::Alias(ty) => captured(ty),
            TypeDefinitionKind::Record { fields: None, .. } | TypeDefinitionKind::Enum { .. } => {
                Vec::new()
            }
        })
        .collect();
    captured.extend(module.macro_hidden_arguments.values().flatten().copied());
    let visible: HashMap<BindingId, String> = module
        .globals
        .iter()
        .map(|global| (global.value.variable.id, global.value.variable.name.clone()))
        .chain(
            module
                .functions
                .iter()
                .map(|function| (function.value.id, function.value.name.clone())),
        )
        .collect();
    let mut functions = std::mem::take(&mut module.functions);
    for function in &mut functions {
        run_scoped(&mut function.value, module, &captured, &visible, run);
    }
    module.functions = functions;
}

fn run_scoped(
    function: &mut Function,
    module: &mut Module,
    captured: &HashSet<BindingId>,
    visible: &HashMap<BindingId, String>,
    run: fn(&mut Function, &mut PassContext),
) {
    if function.body.is_none() {
        return;
    }
    run(
        function,
        &mut PassContext {
            module,
            captured,
            visible,
        },
    );
    let Some(body) = &mut function.body else {
        return;
    };
    let mut scope = Scope::default();
    walk_function_body(body, &mut scope);
    if !scope.inner {
        return;
    }
    let mut names = visible.clone();
    scope.collect = true;
    walk_function_body(body, &mut scope);
    names.extend(scope.names);
    if let Parameters::Prototype { fixed, .. } = &function.parameters {
        names.extend(fixed.iter().filter_map(|parameter| {
            parameter
                .value
                .name
                .clone()
                .map(|name| (parameter.value.id, name))
        }));
    }
    for_each_inner_function(body, &mut |inner| {
        run_scoped(inner, module, captured, &names, run);
    });
}

#[derive(Default)]
struct Scope {
    collect: bool,
    names: Vec<(BindingId, String)>,
    inner: bool,
}

impl Visitor for Scope {
    fn statement(&mut self, statement: &Statement) {
        match statement {
            Statement::Let(variable) if self.collect && !variable.name.is_empty() => {
                self.names.push((variable.id, variable.name.clone()));
            }
            Statement::NestedFunction(_) => self.inner = true,
            #[expect(
                slate::sensitive_wildcard,
                reason = "only declarations and inner functions shape an inner function's scope"
            )]
            _ => {}
        }
    }

    fn value_kind(&mut self, kind: &ValueKind) {
        if matches!(kind, ValueKind::Block(_)) {
            self.inner = true;
        }
    }
}

#[derive(Clone)]
pub struct Passes(Vec<&'static Pass>);

impl Default for Passes {
    fn default() -> Self {
        Self(PASSES.iter().collect())
    }
}

impl Passes {
    pub fn none() -> Self {
        Self(Vec::new())
    }

    pub fn named(names: &str) -> Result<Self, String> {
        if names == "all" {
            return Ok(Self::default());
        }
        names
            .split(',')
            .filter(|name| !name.is_empty())
            .map(|name| {
                PASSES.iter().find(|pass| pass.name == name).ok_or_else(|| {
                    let known: Vec<_> = PASSES.iter().map(|pass| pass.name).collect();
                    format!("unknown pass `{name}` (known: all, {})", known.join(", "))
                })
            })
            .collect::<Result<_, _>>()
            .map(Self)
    }

    pub fn run(&self, module: &mut Module, slot: Slot) {
        self.run_observed(module, slot, |_, _| {});
    }

    pub fn run_observed(
        &self,
        module: &mut Module,
        slot: Slot,
        mut after: impl FnMut(&'static str, &Module),
    ) {
        let mut ran = false;
        for pass in PASSES {
            if pass.slots.contains(&slot)
                && self.0.iter().any(|selected| std::ptr::eq(*selected, pass))
            {
                if let Some(decls) = pass.decls {
                    decls(module);
                }
                if let Some(function) = pass.function {
                    run_functions(module, function);
                }
                ran = true;
                if slate_ir::validate::enabled()
                    && let Err(violation) = slate_ir::validate::validate(module)
                {
                    #[expect(
                        clippy::panic,
                        reason = "IR validation intentionally aborts when a transform produces invalid IR"
                    )]
                    {
                        panic!("pass `{}` produced invalid IR: {violation}", pass.name);
                    }
                }
                after(pass.name, module);
            }
        }
        if ran {
            sweep_retired_nodes(module);
        }
    }
}

fn sweep_retired_nodes(module: &mut Module) {
    let mut live = HashSet::new();
    for definition in &module.types {
        live.insert(definition.id);
        if let TypeDefinitionKind::Record {
            fields: Some(fields),
            ..
        } = &definition.value.kind
        {
            live.extend(fields.iter().map(|field| field.id));
        }
    }
    live.extend(module.asm.iter().map(|asm| asm.id));
    live.extend(module.globals.iter().map(|global| global.id));
    live.extend(module.functions.iter().map(|function| function.id));
    live.extend(module.macro_hoisted_runs.values().map(|run| run.value));
    walk_module_ref(module, &mut LiveNodes { live: &mut live });
    module.c_types.nodes.retain(|id, _| live.contains(id));
    module.metadata.retain(|id, _| live.contains(id));
    module.literal_spellings.retain(|id, _| live.contains(id));
}

struct LiveNodes<'a> {
    live: &'a mut HashSet<NodeId>,
}

impl LiveNodes<'_> {
    fn spans(&mut self, body: &[Span<Statement>]) {
        self.live.extend(body.iter().map(|statement| statement.id));
    }
}

impl ReadVisitor for LiveNodes<'_> {
    fn function(&mut self, function: &Function, _captures: &[BlockCapture]) {
        if let Parameters::Prototype { fixed, .. } = &function.parameters {
            self.live.extend(fixed.iter().map(|parameter| parameter.id));
        }
        if let Some(body) = &function.body {
            self.spans(body);
        }
    }

    fn statement(&mut self, statement: &Statement) {
        match statement {
            Statement::MacroExpansion { body, .. }
            | Statement::Block(body)
            | Statement::Defer(body)
            | Statement::LabeledBlock { body, .. }
            | Statement::Switch { body, .. }
            | Statement::Case { body, .. }
            | Statement::Default { body, .. }
            | Statement::Label { body, .. } => self.spans(body),
            Statement::If {
                then_body,
                else_body,
                ..
            } => {
                self.spans(then_body);
                if let Some(else_body) = else_body {
                    self.spans(else_body);
                }
            }
            Statement::While {
                condition, body, ..
            }
            | Statement::DoWhile {
                condition, body, ..
            } => {
                self.spans(&condition.statements);
                self.spans(body);
            }
            Statement::For {
                init,
                condition,
                increment,
                body,
                ..
            } => {
                self.spans(init);
                if let Some(condition) = condition {
                    self.spans(&condition.statements);
                }
                if let Some(increment) = increment {
                    self.spans(&increment.statements);
                }
                self.spans(body);
            }
            Statement::SehTry { body, handler, .. } => {
                self.spans(body);
                match handler {
                    SehHandler::Except { filter, body } => {
                        self.spans(&filter.statements);
                        self.spans(body);
                    }
                    SehHandler::Finally(body) => self.spans(body),
                }
            }
            Statement::OmpParallel(parallel) => self.spans(&parallel.body),
            Statement::OmpFor(omp) => self.spans(&omp.body),
            Statement::Comment(_)
            | Statement::Null
            | Statement::Fence { .. }
            | Statement::Assert { .. }
            | Statement::NestedFunction(_)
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
            | Statement::SehLeave(_) => {}
        }
    }

    fn value(&mut self, value: &Value) {
        self.live.insert(value.node.id);
        if let ValueKind::StatementExpression(evaluation) = &value.node.value {
            self.spans(&evaluation.statements);
        }
    }

    fn place(&mut self, place: &Place) {
        self.live.insert(place.id);
    }
}
