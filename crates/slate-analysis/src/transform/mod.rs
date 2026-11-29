mod block_flatten;
mod const_fold;
mod dead_temporaries;
mod debug_asserts;
mod decl_init;
mod do_while_zero;
mod inline_temporaries;
mod labeled_blocks;
mod param_copies;
mod structure_goto;
mod truth_canonicalize;
mod truth_locals;
mod unused_extents;

use crate::def_use::captured;
use foldhash::{HashMap, HashSet};
use slate_parser::ast::NodeId;
use slate_parser::ir::*;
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

impl PassContext<'_> {
    pub fn retire(&mut self, nodes: impl IntoIterator<Item = NodeId>) {
        for id in nodes {
            self.module.c_types.nodes.remove(&id);
            self.module.metadata.remove(&id);
            self.module.literal_spellings.remove(&id);
        }
    }
}

pub static PASSES: &[Pass] = &[
    Pass {
        name: "debug-asserts",
        slots: &[Slot::BeforeMacroKeep],
        decls: Some(debug_asserts::transform),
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
        name: "param-copies",
        slots: &[Slot::AfterMacroStrip],
        decls: None,
        function: Some(param_copies::transform),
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
                after(pass.name, module);
            }
        }
    }
}
